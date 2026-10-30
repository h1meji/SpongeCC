#include "classFile.h"

#include <algorithm>
#include <stdexcept>

namespace
{
  using namespace Sponge::JavaHook::Bytecode;

  // Big-endian reader that throws on truncated input
  struct Reader
  {
    const uint8_t *data;
    size_t length;
    size_t pos = 0;

    void Need(size_t n) const
    {
      if (pos + n > length)
        throw std::runtime_error("truncated class file");
    }

    uint8_t U1()
    {
      Need(1);
      return data[pos++];
    }

    uint16_t U2()
    {
      Need(2);
      uint16_t v = static_cast<uint16_t>((data[pos] << 8) | data[pos + 1]);
      pos += 2;
      return v;
    }

    uint32_t U4()
    {
      uint32_t hi = U2();
      return (hi << 16) | U2();
    }

    void Skip(size_t n)
    {
      Need(n);
      pos += n;
    }
  };

  struct Writer
  {
    std::vector<uint8_t> bytes;

    void U1(uint8_t v) { bytes.push_back(v); }
    void U2(uint16_t v)
    {
      bytes.push_back(static_cast<uint8_t>(v >> 8));
      bytes.push_back(static_cast<uint8_t>(v & 0xFF));
    }
    void U4(uint32_t v)
    {
      U2(static_cast<uint16_t>(v >> 16));
      U2(static_cast<uint16_t>(v & 0xFFFF));
    }
    void Raw(const uint8_t *p, size_t n) { bytes.insert(bytes.end(), p, p + n); }
    void Raw(const std::vector<uint8_t> &v) { bytes.insert(bytes.end(), v.begin(), v.end()); }
    void PutU2(size_t at, uint16_t v)
    {
      bytes[at] = static_cast<uint8_t>(v >> 8);
      bytes[at + 1] = static_cast<uint8_t>(v & 0xFF);
    }
    size_t Size() const { return bytes.size(); }
  };

  // Constant pool that keeps the original entries as raw bytes and appends new ones at the end
  class ConstantPool
  {
  public:
    void Load(Reader &r)
    {
      count = r.U2();
      entries.assign(count, Entry{});
      size_t start = r.pos;

      for (uint16_t i = 1; i < count; i++)
      {
        Entry &e = entries[i];
        e.tag = r.U1();

        switch (e.tag)
        {
        case 1: // Utf8
        {
          uint16_t len = r.U2();
          r.Need(len);
          e.utf8.assign(reinterpret_cast<const char *>(r.data + r.pos), len);
          r.Skip(len);
          break;
        }
        case 3: // Integer
        case 4: // Float
          r.Skip(4);
          break;
        case 5: // Long
        case 6: // Double
          r.Skip(8);
          i++; // takes two slots
          break;
        case 7: // Class
          e.a = r.U2();
          break;
        case 8:  // String
        case 16: // MethodType
        case 19: // Module
        case 20: // Package
          r.Skip(2);
          break;
        case 9:  // Fieldref
        case 10: // Methodref
        case 11: // InterfaceMethodref
        case 12: // NameAndType
        case 17: // Dynamic
        case 18: // InvokeDynamic
          e.a = r.U2();
          e.b = r.U2();
          break;
        case 15: // MethodHandle
          r.Skip(3);
          break;
        default:
          throw std::runtime_error("unknown constant pool tag " + std::to_string(e.tag) + " at index " + std::to_string(i));
        }
      }

      raw.Raw(r.data + start, r.pos - start);
    }

    const std::string &Utf8At(uint16_t index) const
    {
      if (index == 0 || index >= entries.size() || entries[index].tag != 1)
        throw std::runtime_error("constant pool index " + std::to_string(index) + " is not a Utf8 entry");
      return entries[index].utf8;
    }

    uint16_t Utf8(const std::string &s)
    {
      for (uint16_t i = 1; i < entries.size(); i++)
        if (entries[i].tag == 1 && entries[i].utf8 == s)
          return i;

      raw.U1(1);
      raw.U2(static_cast<uint16_t>(s.size()));
      raw.Raw(reinterpret_cast<const uint8_t *>(s.data()), s.size());

      Entry e;
      e.tag = 1;
      e.utf8 = s;
      return Append(e);
    }

    uint16_t Class(const std::string &name)
    {
      uint16_t nameIndex = Utf8(name);
      return FindOrAdd(7, nameIndex, 0, false);
    }

    uint16_t Methodref(const std::string &owner, const std::string &name, const std::string &desc)
    {
      uint16_t classIndex = Class(owner);
      uint16_t natIndex = FindOrAdd(12, Utf8(name), Utf8(desc), true);
      return FindOrAdd(10, classIndex, natIndex, true);
    }

    void Write(Writer &w) const
    {
      w.U2(count);
      w.Raw(raw.bytes);
    }

  private:
    struct Entry
    {
      uint8_t tag = 0;
      uint16_t a = 0;
      uint16_t b = 0;
      std::string utf8;
    };

    uint16_t FindOrAdd(uint8_t tag, uint16_t a, uint16_t b, bool twoOperands)
    {
      for (uint16_t i = 1; i < entries.size(); i++)
        if (entries[i].tag == tag && entries[i].a == a && (!twoOperands || entries[i].b == b))
          return i;

      raw.U1(tag);
      raw.U2(a);
      if (twoOperands)
        raw.U2(b);

      Entry e;
      e.tag = tag;
      e.a = a;
      e.b = b;
      return Append(e);
    }

    uint16_t Append(const Entry &e)
    {
      if (count == 0xFFFF)
        throw std::runtime_error("constant pool is full");

      entries.push_back(e);
      return count++;
    }

    uint16_t count = 0;
    std::vector<Entry> entries;
    Writer raw;
  };

  bool IsWide(char type) { return type == 'J' || type == 'D'; }

  void PushInt(Writer &w, int value)
  {
    if (value >= -1 && value <= 5)
      w.U1(static_cast<uint8_t>(0x03 + value)); // iconst_<n>
    else if (value >= -128 && value <= 127)
    {
      w.U1(0x10); // bipush
      w.U1(static_cast<uint8_t>(value));
    }
    else
    {
      w.U1(0x11); // sipush
      w.U2(static_cast<uint16_t>(value));
    }
  }

  void LoadLocal(Writer &w, char type, int slot)
  {
    // opcodes per kind: {xload, xload_0}
    uint8_t load, load0;
    switch (type)
    {
    case 'J': load = 0x16, load0 = 0x1E; break;
    case 'F': load = 0x17, load0 = 0x22; break;
    case 'D': load = 0x18, load0 = 0x26; break;
    case 'L':
    case '[': load = 0x19, load0 = 0x2A; break;
    default: load = 0x15, load0 = 0x1A; break; // Z B C S I
    }

    if (slot <= 3)
      w.U1(static_cast<uint8_t>(load0 + slot));
    else if (slot <= 255)
    {
      w.U1(load);
      w.U1(static_cast<uint8_t>(slot));
    }
    else
    {
      w.U1(0xC4); // wide
      w.U1(load);
      w.U2(static_cast<uint16_t>(slot));
    }
  }

  // Box a primitive on top of the stack into its wrapper object
  void Box(Writer &w, ConstantPool &cp, char type)
  {
    const char *owner = nullptr;
    const char *desc = nullptr;
    switch (type)
    {
    case 'Z': owner = "java/lang/Boolean", desc = "(Z)Ljava/lang/Boolean;"; break;
    case 'B': owner = "java/lang/Byte", desc = "(B)Ljava/lang/Byte;"; break;
    case 'C': owner = "java/lang/Character", desc = "(C)Ljava/lang/Character;"; break;
    case 'S': owner = "java/lang/Short", desc = "(S)Ljava/lang/Short;"; break;
    case 'I': owner = "java/lang/Integer", desc = "(I)Ljava/lang/Integer;"; break;
    case 'J': owner = "java/lang/Long", desc = "(J)Ljava/lang/Long;"; break;
    case 'F': owner = "java/lang/Float", desc = "(F)Ljava/lang/Float;"; break;
    case 'D': owner = "java/lang/Double", desc = "(D)Ljava/lang/Double;"; break;
    default: return; // already a reference
    }

    w.U1(0xB8); // invokestatic
    w.U2(cp.Methodref(owner, "valueOf", desc));
  }

  // Builds:
  //   if (JavaHookBridge.enter(id, this|null, new Object[]{args...}))
  //     return JavaHookBridge.retX();
  //   <original code>
  // The prologue leaves the stack empty and doesn't touch any locals, so the original code still sees
  // the exact same frame it would have seen on method entry.
  std::vector<uint8_t> BuildPrologue(ConstantPool &cp, int hookId, bool isStatic,
                                     const std::vector<std::string> &params, const std::string &ret)
  {
    Writer body;

    body.U1(0x11); // sipush id
    body.U2(static_cast<uint16_t>(hookId));

    body.U1(isStatic ? 0x01 : 0x2A); // aconst_null | aload_0

    if (params.empty())
      body.U1(0x01); // aconst_null
    else
    {
      PushInt(body, static_cast<int>(params.size()));
      body.U1(0xBD); // anewarray Object
      body.U2(cp.Class("java/lang/Object"));

      int slot = isStatic ? 0 : 1;
      for (size_t i = 0; i < params.size(); i++)
      {
        char type = params[i][0];

        body.U1(0x59); // dup
        PushInt(body, static_cast<int>(i));
        LoadLocal(body, type, slot);
        Box(body, cp, type);
        body.U1(0x53); // aastore

        slot += IsWide(type) ? 2 : 1;
      }
    }

    body.U1(0xB8); // invokestatic enter
    body.U2(cp.Methodref(BRIDGE_CLASS, "enter", "(ILjava/lang/Object;[Ljava/lang/Object;)Z"));

    size_t branchAt = body.Size();
    body.U1(0x99); // ifeq <original code>, patched below
    body.U2(0);

    char retType = ret[0];
    switch (retType)
    {
    case 'V':
      body.U1(0xB1); // return
      break;
    case 'J':
      body.U1(0xB8);
      body.U2(cp.Methodref(BRIDGE_CLASS, "retJ", "()J"));
      body.U1(0xAD); // lreturn
      break;
    case 'F':
      body.U1(0xB8);
      body.U2(cp.Methodref(BRIDGE_CLASS, "retF", "()F"));
      body.U1(0xAE); // freturn
      break;
    case 'D':
      body.U1(0xB8);
      body.U2(cp.Methodref(BRIDGE_CLASS, "retD", "()D"));
      body.U1(0xAF); // dreturn
      break;
    case 'L':
    case '[':
    {
      body.U1(0xB8);
      body.U2(cp.Methodref(BRIDGE_CLASS, "retA", "()Ljava/lang/Object;"));

      std::string castTo = retType == 'L' ? ret.substr(1, ret.size() - 2) : ret;
      if (castTo != "java/lang/Object")
      {
        body.U1(0xC0); // checkcast
        body.U2(cp.Class(castTo));
      }
      body.U1(0xB0); // areturn
      break;
    }
    default: // Z B C S I all travel as int
      body.U1(0xB8);
      body.U2(cp.Methodref(BRIDGE_CLASS, "retI", "()I"));
      body.U1(0xAC); // ireturn
      break;
    }

    // Pad the front with nops so the prologue is a multiple of 4 bytes long:
    // tableswitch/lookupswitch padding depends on the absolute offset, so the original code must keep its alignment
    size_t pad = (4 - body.Size() % 4) % 4;
    std::vector<uint8_t> code(pad, 0x00);
    code.insert(code.end(), body.bytes.begin(), body.bytes.end());

    int16_t jump = static_cast<int16_t>(body.Size() - branchAt); // lands on the first original instruction
    code[pad + branchAt + 1] = static_cast<uint8_t>(static_cast<uint16_t>(jump) >> 8);
    code[pad + branchAt + 2] = static_cast<uint8_t>(jump & 0xFF);

    return code;
  }

  // Worst case during the prologue: id, self, array, array, index, long/double (2) = 7
  constexpr uint16_t PROLOGUE_MAX_STACK = 7;

  void CopyVerificationType(Reader &r, Writer &w, uint16_t shift)
  {
    uint8_t tag = r.U1();
    w.U1(tag);
    if (tag == 7) // Object_variable_info
      w.U2(r.U2());
    else if (tag == 8) // Uninitialized_variable_info stores the offset of its `new` instruction
      w.U2(static_cast<uint16_t>(r.U2() + shift));
  }

  void WriteSameFrame(Writer &w, uint16_t delta)
  {
    if (delta <= 63)
      w.U1(static_cast<uint8_t>(delta));
    else
    {
      w.U1(251); // same_frame_extended
      w.U2(delta);
    }
  }

  // Re-encodes a StackMapTable for code that has `shift` bytes inserted in front of it.
  // Adds a same_frame at the end of the prologue (the ifeq target) unless the original code already has a frame at offset 0.
  std::vector<uint8_t> RewriteStackMapTable(Reader r, uint16_t shift)
  {
    uint16_t count = r.U2();

    Writer frames;
    uint16_t written = 0;

    for (uint16_t i = 0; i < count; i++)
    {
      uint8_t type = r.U1();
      uint16_t delta;
      Writer rest;
      enum { SAME, SAME_LOCALS_1, OTHER } kind;

      if (type <= 63)
        kind = SAME, delta = type;
      else if (type <= 127)
      {
        kind = SAME_LOCALS_1, delta = type - 64;
        CopyVerificationType(r, rest, shift);
      }
      else if (type == 247)
      {
        kind = SAME_LOCALS_1, delta = r.U2();
        CopyVerificationType(r, rest, shift);
      }
      else if (type >= 248 && type <= 250) // chop
        kind = OTHER, delta = r.U2();
      else if (type == 251)
        kind = SAME, delta = r.U2();
      else if (type >= 252 && type <= 254) // append
      {
        kind = OTHER, delta = r.U2();
        for (int k = 0; k < type - 251; k++)
          CopyVerificationType(r, rest, shift);
      }
      else if (type == 255) // full_frame
      {
        kind = OTHER, delta = r.U2();
        uint16_t locals = r.U2();
        rest.U2(locals);
        for (uint16_t k = 0; k < locals; k++)
          CopyVerificationType(r, rest, shift);
        uint16_t stack = r.U2();
        rest.U2(stack);
        for (uint16_t k = 0; k < stack; k++)
          CopyVerificationType(r, rest, shift);
      }
      else
        throw std::runtime_error("invalid stack map frame type " + std::to_string(type));

      if (i == 0)
      {
        // The first frame's delta is its absolute offset; later deltas are relative and stay valid
        if (delta == 0)
          delta = shift; // original code already has a frame at its start, it doubles as our branch target
        else
        {
          WriteSameFrame(frames, shift);
          written++;
          delta = static_cast<uint16_t>(delta - 1);
        }
      }

      switch (kind)
      {
      case SAME:
        WriteSameFrame(frames, delta);
        break;
      case SAME_LOCALS_1:
        if (delta <= 63)
          frames.U1(static_cast<uint8_t>(64 + delta));
        else
        {
          frames.U1(247);
          frames.U2(delta);
        }
        break;
      case OTHER:
        frames.U1(type);
        frames.U2(delta);
        break;
      }
      frames.Raw(rest.bytes);
      written++;
    }

    if (count == 0)
    {
      WriteSameFrame(frames, shift);
      written++;
    }

    Writer out;
    out.U2(written);
    out.Raw(frames.bytes);
    return out.bytes;
  }

  std::vector<uint8_t> RewriteCode(ConstantPool &cp, uint16_t majorVersion, const uint8_t *data, size_t length,
                                   const std::vector<uint8_t> &prologue)
  {
    Reader r{data, length};
    Writer w;

    uint16_t shift = static_cast<uint16_t>(prologue.size());

    uint16_t maxStack = r.U2();
    uint16_t maxLocals = r.U2();
    uint32_t codeLength = r.U4();
    if (codeLength + shift > 65535)
      throw std::runtime_error("method is too large to hook");

    w.U2(std::max(maxStack, PROLOGUE_MAX_STACK));
    w.U2(maxLocals);
    w.U4(codeLength + shift);
    w.Raw(prologue);
    r.Need(codeLength);
    w.Raw(data + r.pos, codeLength);
    r.Skip(codeLength);

    uint16_t exceptions = r.U2();
    w.U2(exceptions);
    for (uint16_t i = 0; i < exceptions; i++)
    {
      w.U2(r.U2() + shift); // start_pc
      w.U2(r.U2() + shift); // end_pc
      w.U2(r.U2() + shift); // handler_pc
      w.U2(r.U2());         // catch_type
    }

    uint16_t attributes = r.U2();
    size_t countAt = w.Size();
    w.U2(attributes);

    bool hasStackMap = false;
    for (uint16_t i = 0; i < attributes; i++)
    {
      uint16_t nameIndex = r.U2();
      uint32_t attrLength = r.U4();
      r.Need(attrLength);
      Reader attr{data + r.pos, attrLength};
      const std::string &name = cp.Utf8At(nameIndex);

      Writer body;
      if (name == "LineNumberTable")
      {
        uint16_t n = attr.U2();
        body.U2(n);
        for (uint16_t k = 0; k < n; k++)
        {
          body.U2(attr.U2() + shift); // start_pc
          body.U2(attr.U2());         // line_number
        }
      }
      else if (name == "LocalVariableTable" || name == "LocalVariableTypeTable")
      {
        uint16_t n = attr.U2();
        body.U2(n);
        for (uint16_t k = 0; k < n; k++)
        {
          body.U2(attr.U2() + shift); // start_pc
          body.U2(attr.U2());         // length
          body.U2(attr.U2());         // name_index
          body.U2(attr.U2());         // descriptor/signature_index
          body.U2(attr.U2());         // index
        }
      }
      else if (name == "StackMapTable")
      {
        hasStackMap = true;
        body.Raw(RewriteStackMapTable(attr, shift));
      }
      else
        body.Raw(data + r.pos, attrLength);

      r.Skip(attrLength);

      w.U2(nameIndex);
      w.U4(static_cast<uint32_t>(body.Size()));
      w.Raw(body.bytes);
    }

    // Class files from Java 6 on are verified with stack maps, and the ifeq target needs a frame
    if (!hasStackMap && majorVersion >= 50)
    {
      Writer body;
      body.U2(1);
      WriteSameFrame(body, shift);

      w.U2(cp.Utf8("StackMapTable"));
      w.U4(static_cast<uint32_t>(body.Size()));
      w.Raw(body.bytes);
      w.PutU2(countAt, attributes + 1);
    }

    return w.bytes;
  }

  void SkipAttributes(Reader &r)
  {
    uint16_t count = r.U2();
    for (uint16_t i = 0; i < count; i++)
    {
      r.Skip(2);
      r.Skip(r.U4());
    }
  }
}

bool Sponge::JavaHook::Bytecode::ParseDescriptor(const std::string &desc, std::vector<std::string> &params, std::string &ret)
{
  params.clear();
  ret.clear();

  if (desc.size() < 3 || desc[0] != '(')
    return false;

  auto readType = [&](size_t &i, std::string &out) -> bool
  {
    size_t start = i;
    while (i < desc.size() && desc[i] == '[')
      i++;
    if (i >= desc.size())
      return false;

    switch (desc[i])
    {
    case 'Z': case 'B': case 'C': case 'S': case 'I': case 'J': case 'F': case 'D':
      i++;
      break;
    case 'L':
    {
      size_t end = desc.find(';', i);
      if (end == std::string::npos || end == i + 1)
        return false;
      i = end + 1;
      break;
    }
    default:
      return false;
    }

    out = desc.substr(start, i - start);
    return true;
  };

  size_t i = 1;
  while (i < desc.size() && desc[i] != ')')
  {
    std::string type;
    if (!readType(i, type))
      return false;
    params.push_back(type);
  }

  if (i >= desc.size())
    return false;
  i++; // ')'

  if (i < desc.size() && desc[i] == 'V')
  {
    ret = "V";
    i++;
  }
  else if (!readType(i, ret))
    return false;

  return i == desc.size();
}

bool Sponge::JavaHook::Bytecode::PatchClass(const uint8_t *data, size_t length, const std::vector<MethodPatch> &patches,
                                            std::vector<uint8_t> &out, std::string &error)
{
  try
  {
    Reader r{data, length};
    if (r.U4() != 0xCAFEBABE)
      throw std::runtime_error("bad class file magic");

    r.Skip(2); // minor
    uint16_t major = r.U2();

    ConstantPool cp;
    cp.Load(r);

    size_t afterPool = r.pos;
    r.Skip(6); // access_flags, this_class, super_class
    r.Skip(2 * static_cast<size_t>(r.U2())); // interfaces

    uint16_t fields = r.U2();
    for (uint16_t i = 0; i < fields; i++)
    {
      r.Skip(6);
      SkipAttributes(r);
    }

    size_t methodsStart = r.pos;
    uint16_t methodCount = r.U2();

    Writer methods;
    methods.U2(methodCount);

    std::vector<bool> patched(patches.size(), false);

    for (uint16_t m = 0; m < methodCount; m++)
    {
      size_t methodStart = r.pos;
      uint16_t access = r.U2();
      const std::string &name = cp.Utf8At(r.U2());
      const std::string &desc = cp.Utf8At(r.U2());

      const MethodPatch *patch = nullptr;
      for (size_t p = 0; p < patches.size(); p++)
      {
        if (patches[p].name == name && patches[p].desc == desc)
        {
          patch = &patches[p];
          patched[p] = true;
        }
      }

      if (!patch)
      {
        SkipAttributes(r);
        methods.Raw(data + methodStart, r.pos - methodStart);
        continue;
      }

      if (name == "<init>" || name == "<clinit>")
        throw std::runtime_error("constructors and static initializers can't be hooked");

      std::vector<std::string> params;
      std::string ret;
      if (!ParseDescriptor(desc, params, ret))
        throw std::runtime_error("invalid method descriptor " + desc);

      bool isStatic = (access & 0x0008) != 0;
      std::vector<uint8_t> prologue = BuildPrologue(cp, patch->hookId, isStatic, params, ret);

      methods.Raw(data + methodStart, 6);

      uint16_t attributes = r.U2();
      methods.U2(attributes);

      bool hasCode = false;
      for (uint16_t a = 0; a < attributes; a++)
      {
        uint16_t nameIndex = r.U2();
        uint32_t attrLength = r.U4();
        r.Need(attrLength);

        if (cp.Utf8At(nameIndex) == "Code")
        {
          hasCode = true;
          std::vector<uint8_t> code = RewriteCode(cp, major, data + r.pos, attrLength, prologue);
          methods.U2(nameIndex);
          methods.U4(static_cast<uint32_t>(code.size()));
          methods.Raw(code);
        }
        else
          methods.Raw(data + r.pos - 6, attrLength + 6);

        r.Skip(attrLength);
      }

      if (!hasCode)
        throw std::runtime_error(name + desc + " has no bytecode (abstract or native)");
    }

    size_t methodsEnd = r.pos;

    for (size_t p = 0; p < patches.size(); p++)
    {
      if (!patched[p])
        throw std::runtime_error("method " + patches[p].name + patches[p].desc + " isn't in the class file (generated by the JVM?)");
    }

    Writer w;
    w.Raw(data, 8); // magic, minor, major
    cp.Write(w);
    w.Raw(data + afterPool, methodsStart - afterPool);
    w.Raw(methods.bytes);
    w.Raw(data + methodsEnd, length - methodsEnd);

    out = std::move(w.bytes);
    return true;
  }
  catch (const std::exception &e)
  {
    error = e.what();
    return false;
  }
}

std::vector<uint8_t> Sponge::JavaHook::Bytecode::BuildBridgeClass()
{
  struct NativeMethod
  {
    const char *name;
    const char *desc;
  };

  const NativeMethod natives[] = {
      {"enter", "(ILjava/lang/Object;[Ljava/lang/Object;)Z"},
      {"retI", "()I"},
      {"retJ", "()J"},
      {"retF", "()F"},
      {"retD", "()D"},
      {"retA", "()Ljava/lang/Object;"},
  };

  // Constant pool: 1 this name, 2 this class, 3 super name, 4 super class, then name/desc pairs
  Writer w;
  w.U4(0xCAFEBABE);
  w.U2(0);  // minor
  w.U2(50); // Java 6, loads on every JVM Minecraft runs on

  const uint16_t nativeCount = sizeof(natives) / sizeof(natives[0]);
  w.U2(static_cast<uint16_t>(5 + nativeCount * 2));

  auto utf8 = [&](const char *s)
  {
    std::string str(s);
    w.U1(1);
    w.U2(static_cast<uint16_t>(str.size()));
    w.Raw(reinterpret_cast<const uint8_t *>(str.data()), str.size());
  };

  utf8(BRIDGE_CLASS);
  w.U1(7);
  w.U2(1);
  utf8("java/lang/Object");
  w.U1(7);
  w.U2(3);
  for (const NativeMethod &n : natives)
  {
    utf8(n.name);
    utf8(n.desc);
  }

  w.U2(0x0031); // public final super
  w.U2(2);      // this_class
  w.U2(4);      // super_class
  w.U2(0);      // interfaces
  w.U2(0);      // fields

  w.U2(nativeCount);
  for (uint16_t i = 0; i < nativeCount; i++)
  {
    w.U2(0x0109); // public static native
    w.U2(static_cast<uint16_t>(5 + i * 2));
    w.U2(static_cast<uint16_t>(6 + i * 2));
    w.U2(0); // attributes
  }

  w.U2(0); // class attributes
  return w.bytes;
}
