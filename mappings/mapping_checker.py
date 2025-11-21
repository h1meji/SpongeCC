import os
import json
import re
from collections import defaultdict

FORMAT_REGEX = re.compile(r"^[NS]\|[^|]+\|[^|]+$")


def validate_mapping_string(value, class_name, entry_type, entry_name, file, errors):
    """Check mapping string format N|sig|name."""
    if not FORMAT_REGEX.match(value):
        errors.append(
            f"[FORMAT ERROR] In '{file}', class '{class_name}', {entry_type} '{entry_name}': '{value}'"
        )


def process_json_file(path, errors, aggregated):
    """Load and validate a single JSON mapping file."""
    try:
        with open(path, "r", encoding="utf-8") as f:
            data = json.load(f)
    except Exception as e:
        errors.append(f"[JSON ERROR] Could not parse '{path}': {e}")
        return

    if not isinstance(data, dict):
        errors.append(f"[STRUCTURE ERROR] '{path}' top-level is not an object/dict")
        return

    file_id = os.path.basename(path)

    for class_name, class_data in data.items():
        if not isinstance(class_data, dict):
            errors.append(f"[STRUCTURE ERROR] In '{file_id}', class '{class_name}' is not an object")
            continue

        aggregated["classes"][file_id].add(class_name)

        # Validate class structure
        fields = class_data.get("fields", {})
        methods = class_data.get("methods", {})

        if isinstance(fields, dict):
            for field_name, value in fields.items():
                aggregated["fields"][(class_name, field_name)].add(file_id)
                validate_mapping_string(value, class_name, "field", field_name, file_id, errors)
        else:
            errors.append(f"[STRUCTURE ERROR] In '{file_id}', fields of '{class_name}' is not a dict")

        if isinstance(methods, dict):
            for method_name, value in methods.items():
                aggregated["methods"][(class_name, method_name)].add(file_id)
                validate_mapping_string(value, class_name, "method", method_name, file_id, errors)
        else:
            errors.append(f"[STRUCTURE ERROR] In '{file_id}', methods of '{class_name}' is not a dict")


def scan_folder(folder_path):
    """Scan mapping files and aggregate coverage info."""
    errors = []
    aggregated = {
        "classes": defaultdict(set),  # file -> set(classes)
        "fields": defaultdict(set),   # (class, field) -> files
        "methods": defaultdict(set),  # (class, method) -> files
        "files": set()
    }

    for root, _, files in os.walk(folder_path):
        for file in files:
            if not file.endswith(".json"):
                continue
            if file == "versions.json":
                continue  # skip

            full_path = os.path.join(root, file)
            aggregated["files"].add(file)
            process_json_file(full_path, errors, aggregated)

    return errors, aggregated


def find_missing(aggregated):
    """Find classes/fields/methods missing in some files."""
    all_files = aggregated["files"]
    missing_report = []

    # Classes missing
    all_classes = set().union(*aggregated["classes"].values())
    for cls in all_classes:
        present_in = {f for f, classes in aggregated["classes"].items() if cls in classes}
        missing_in = all_files - present_in
        if missing_in:
            missing_report.append(f"[MISSING CLASS] '{cls}' missing in: {sorted(missing_in)}")

    # Fields missing
    for (cls, field), files in aggregated["fields"].items():
        missing_in = all_files - files
        if missing_in:
            missing_report.append(
                f"[MISSING FIELD] {cls}.{field} missing in: {sorted(missing_in)}"
            )

    # Methods missing
    for (cls, method), files in aggregated["methods"].items():
        missing_in = all_files - files
        if missing_in:
            missing_report.append(
                f"[MISSING METHOD] {cls}.{method} missing in: {sorted(missing_in)}"
            )

    return missing_report


if __name__ == "__main__":
    folder = "."

    errors, aggregated = scan_folder(folder)
    missing = find_missing(aggregated)

    if not errors:
        print("✔ No format/structure errors detected.")
    else:
        print("\n=== FORMAT / STRUCTURE ERRORS ===")
        for e in errors:
            print(e)

    if not missing:
        print("✔ No missing classes/fields/methods between mapping files.")
    else:
        print("\n=== COMPLETENESS REPORT ===")
        for m in missing:
            print(m)

    print("\nDone.")
