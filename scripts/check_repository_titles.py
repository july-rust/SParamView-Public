"""Report Korean text in GitHub titles without inspecting localized document bodies."""
import json
import os
from pathlib import Path
import re

HANGUL = re.compile(r"[\u1100-\u11ff\u3130-\u318f\ua960-\ua97f\uac00-\ud7ff\uffa0-\uffdc]")


def subjects(event):
    """Inspect the PR title or the subject of the pushed tip."""
    if event.get("pull_request"):
        yield "pull request title", event["pull_request"]["title"]
    elif event.get("head_commit"):
        yield "commit subject", event["head_commit"]["message"].partition("\n")[0]


def warnings(event):
    for kind, title in subjects(event):
        if HANGUL.search(title):
            yield f"Use English for the {kind}. Keep Korean text in localized documentation."


if __name__ == "__main__":
    payload = json.loads(Path(os.environ["GITHUB_EVENT_PATH"]).read_text(encoding="utf-8"))
    for message in warnings(payload):
        print(f"::warning title=Repository language::{message}")
