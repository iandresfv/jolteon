#!/usr/bin/env python3
import sys

from garmin_fit_sdk import Decoder, Profile, Stream

BYTE_BASE_TYPE = 0x0D
FIRST_PRINTABLE = 0x20
DELETE = 0x7F


def quoted(text):
    out = ['"']
    for character in text:
        code = ord(character)
        if character in '"\\':
            out.append("\\" + character)
        elif code < FIRST_PRINTABLE or code == DELETE:
            out.append(f"\\x{code:02x}")
        else:
            out.append(character)
    out.append('"')
    return "".join(out)


def element_text(value, base_type):
    if value is None:
        return "-"
    if isinstance(value, float):
        return format(value, ".17g")
    if isinstance(value, int):
        if base_type == BYTE_BASE_TYPE:
            return f"0x{value:02x}"
        return str(value)
    if isinstance(value, str):
        return quoted(value)
    raise TypeError(f"unexpected value {value!r}")


def value_text(value, base_type):
    if isinstance(value, list) and base_type == BYTE_BASE_TYPE:
        return "0x" + "".join(f"{byte:02x}" for byte in value)
    if isinstance(value, list):
        return "[" + ",".join(element_text(element, base_type) for element in value) + "]"
    return element_text(value, base_type)


def field_numbers(global_number):
    fields = Profile["messages"].get(global_number, {}).get("fields", {})
    return {field["name"]: number for number, field in fields.items()}


class CanonicalDump:
    def __init__(self):
        self.base_types = {}
        self.lines = []

    def on_definition(self, definition):
        self.base_types[definition["global_mesg_num"]] = {
            field["field_id"]: field["base_type"] for field in definition["field_definitions"]
        }

    def on_message(self, global_number, message):
        names = field_numbers(global_number)
        base_types = self.base_types.get(global_number, {})
        fields = []
        for key, value in message.items():
            number = key if isinstance(key, int) else names.get(key)
            if number is None:
                continue
            fields.append((number, value_text(value, base_types.get(number))))
        fields.sort(key=lambda field: field[0])
        self.lines.append(
            " | ".join([f"message {global_number}"] + [f"{number}={text}" for number, text in fields])
        )


def main(arguments):
    if len(arguments) != 2:
        print("usage: reference_dump.py FILE", file=sys.stderr)
        return 2
    path = arguments[1]
    dump = CanonicalDump()
    decoder = Decoder(Stream.from_file(path))
    _, errors = decoder.read(
        apply_scale_and_offset=False,
        convert_datetimes_to_dates=False,
        convert_types_to_strings=False,
        enable_crc_check=True,
        expand_sub_fields=False,
        expand_components=False,
        merge_heart_rates=False,
        mesg_listener=dump.on_message,
        mesg_definition_listener=dump.on_definition,
    )
    if errors:
        print(f"{path}: {errors[0]}", file=sys.stderr)
        return 1
    sys.stdout.reconfigure(encoding="utf-8")
    for line in dump.lines:
        print(line)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
