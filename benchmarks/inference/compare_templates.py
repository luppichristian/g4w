"""Compare a pinned publisher template with a verified GGUF template.

This is an offline benchmark utility, not the runtime's model loader. It uses
the independent Hugging Face tokenizers and Jinja implementations.
"""

import argparse
import hashlib
import json
import pathlib
import subprocess
import sys

from jinja2 import Environment
from tokenizers import Tokenizer

MANIFEST = pathlib.Path(__file__).with_name("qwen-provisional.json")
MESSAGES = [
    {"role": "system", "content": "You are a precise coding assistant."},
    {"role": "user", "content": "Return the sum of 19 and 23."},
]
TOOLS = [{"type": "function", "function": {"name": "add", "description": "Add two integers",
          "parameters": {"type": "object", "properties": {"a": {"type": "integer"},
          "b": {"type": "integer"}}, "required": ["a", "b"]}}}]


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def evaluate(model, tokenizer_file, config_file, verifier):
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    result = subprocess.run([str(verifier), str(model)], capture_output=True, text=True)
    if result.returncode != 0:
        raise ValueError(f"model preflight failed: {result.stderr.strip()}")
    reference = manifest["publisher_reference"]
    tokenizer_data = tokenizer_file.read_bytes()
    config_data = config_file.read_bytes()
    if sha256(tokenizer_data) != reference["tokenizer_json_sha256"]:
        raise ValueError("publisher tokenizer hash mismatch")
    if sha256(config_data) != reference["tokenizer_config_json_sha256"]:
        raise ValueError("publisher tokenizer config hash mismatch")
    template = json.loads(config_data)["chat_template"]
    if sha256(template.encode("utf-8")) != reference["chat_template_utf8_sha256"]:
        raise ValueError("publisher template hash mismatch")
    selected = manifest["model"]["embedded_template_utf8_range"]
    with model.open("rb") as stream:
        stream.seek(selected["offset"])
        embedded_bytes = stream.read(selected["size"])
    if len(embedded_bytes) != selected["size"] or sha256(embedded_bytes) != selected["sha256"]:
        raise ValueError("embedded template hash mismatch")
    embedded = embedded_bytes.decode("utf-8")
    tokenizer = Tokenizer.from_file(str(tokenizer_file))
    environment = Environment()
    report = {}
    for name, tools in (("plain", None), ("tools", TOOLS)):
        inputs = {"messages": MESSAGES, "tools": tools, "add_generation_prompt": True}
        expected = environment.from_string(template).render(**inputs)
        observed = environment.from_string(embedded).render(**inputs)
        report[name] = {
            "match": expected == observed,
            "reference_sha256": sha256(expected.encode("utf-8")),
            "embedded_sha256": sha256(observed.encode("utf-8")),
            "reference_tokens": tokenizer.encode(expected, add_special_tokens=False).ids,
            "embedded_tokens": tokenizer.encode(observed, add_special_tokens=False).ids,
        }
    return report


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--model", type=pathlib.Path, required=True)
    parser.add_argument("--tokenizer", type=pathlib.Path, required=True)
    parser.add_argument("--config", type=pathlib.Path, required=True)
    parser.add_argument("--preflight", type=pathlib.Path, required=True)
    args = parser.parse_args()
    try:
        report = evaluate(args.model, args.tokenizer, args.config, args.preflight)
    except (OSError, ValueError, KeyError) as error:
        print(f"reference comparison failed: {error}", file=sys.stderr)
        return 2
    print(json.dumps(report, indent=2))
    return 0 if all(case["match"] for case in report.values()) else 1


if __name__ == "__main__":
    raise SystemExit(main())
