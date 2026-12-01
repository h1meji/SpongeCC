import os
import sys

def file_to_hex_array(path):
    """Read a file as raw bytes and return a list of hex strings."""
    with open(path, "rb") as f:
        data = f.read()
    return data, [f"0x{byte:02X}" for byte in data]


def sanitize_identifier(name):
    """Convert file name into a valid C++ identifier (without extension)."""
    # Remove extension (.json)
    if "." in name:
        name = name.rsplit(".", 1)[0]
    # Replace illegal characters
    name = name.replace("-", "_")
    return ''.join(c if c.isalnum() or c == "_" else "_" for c in name)


def generate_cpp_array(identifier, hex_values, size):
    """Generate the C++ uint8_t array block as a formatted string."""
    lines = []
    lines.append(f"inline const uint8_t {identifier}[{size}] = {{")

    # Wrap at 16 hex values per line
    for i in range(0, len(hex_values), 16):
        chunk = ", ".join(hex_values[i:i+16])
        lines.append(f"    {chunk},")
    
    # Remove last comma
    if lines[-1].endswith(","):
        lines[-1] = lines[-1][:-1]

    lines.append("};\n")
    return "\n".join(lines)


def main():
    folder = "."
    output = ""

    if len(sys.argv) > 1:
        output = sys.argv[1]
    else:
        output = input("Enter output header file path (.h): ").strip()

    cpp_blocks = []

    for root, dirs, files in os.walk(folder):
        dirs.sort()  # stable output order on every machine
        for file in sorted(files):
            if not file.endswith(".json"):
                continue  # only JSON files

            full_path = os.path.join(root, file)

            raw_data, hex_values = file_to_hex_array(full_path)
            identifier = sanitize_identifier(file)

            cpp_block = generate_cpp_array(identifier, hex_values, len(raw_data))
            cpp_blocks.append(cpp_block)

    # Write to final header file
    with open(output, "w", encoding="utf-8") as out:
        out.write("// Auto-generated JSON → C++ hex header\n")
        out.write("#pragma once\n#include <cstdint>\n\n")
        for block in cpp_blocks:
            out.write(block)

    print(f"\n✔ Done! Wrote {len(cpp_blocks)} arrays to:")
    print(f"  {output}")


if __name__ == "__main__":
    main()
