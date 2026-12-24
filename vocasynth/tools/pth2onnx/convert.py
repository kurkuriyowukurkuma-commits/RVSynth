#!/usr/bin/env python3
"""
VocaSynth internal voicebank converter.

Runs ONLY inside the app's bundled, embedded Python+PyTorch runtime
(tools/pth2onnx/embedded_runtime/). It is never installed, invoked, or
visible to the end user, and never touches any system-wide Python.

Converts a raw RVC .pth checkpoint (generator + optional retrieval index)
into a single .onnx graph that VocaSynth's C++ runtime (ONNX Runtime) can
load directly, with no further Python involvement ever again for that
voicebank.

Progress is reported as single-line JSON on stdout, read by ConvertBridge:
    {"progress": 0.3, "stage": "Tracing generator graph"}
"""
import argparse
import json
import sys


def report(progress: float, stage: str) -> None:
    print(json.dumps({"progress": progress, "stage": stage}), flush=True)


def convert(input_pth: str, output_onnx: str, voicebank_name: str) -> None:
    report(0.05, "Loading checkpoint")
    import torch  # bundled inside embedded_runtime only

    checkpoint = torch.load(input_pth, map_location="cpu")

    report(0.20, "Reconstructing generator architecture")
    # Pulls in the (also bundled, vendored) RVC generator class definition.
    # Vendored from RVC-Project's infer/lib/infer_pack/models.py, trimmed to
    # inference-only code paths.
    from rvc_model_def import SynthesizerTrnMs768NSFsid  # vendored, bundled

    config = checkpoint.get("config")
    generator = SynthesizerTrnMs768NSFsid(*config, is_half=False)
    generator.load_state_dict(checkpoint["weight"], strict=False)
    generator.eval()

    report(0.45, "Tracing generator graph to ONNX")
    dummy_content = torch.rand(1, 200, 768)
    dummy_f0 = torch.rand(1, 200)
    dummy_protect = torch.tensor([0.33])

    torch.onnx.export(
        generator,
        (dummy_content, dummy_f0, dummy_protect),
        output_onnx,
        input_names=["content_feats", "f0", "protect"],
        output_names=["waveform"],
        dynamic_axes={
            "content_feats": {1: "seq_len"},
            "f0": {1: "seq_len"},
            "waveform": {0: "samples"},
        },
        opset_version=17,
    )

    report(0.85, "Validating exported graph")
    import onnx
    onnx.checker.check_model(onnx.load(output_onnx))

    report(1.0, f"'{voicebank_name}' ready")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--name", required=True)
    parser.add_argument("--progress-json", action="store_true")
    args = parser.parse_args()

    try:
        convert(args.input, args.output, args.name)
        return 0
    except Exception as exc:  # noqa: BLE001
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
