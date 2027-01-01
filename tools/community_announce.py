"""Send a Discord-compatible rich embed for a published release or pull request."""
import json
import os
import urllib.request


def embed_payload(event_name, event):
    repo = event["repository"]
    if event_name == "release":
        item = event["release"]
        title = f"🚀 ViceWalker {item['tag_name']}"
        description = item.get("body") or "A new ViceWalker release is available."
        color = 0x5865F2
        label = "View release and downloads"
        image = f"https://raw.githubusercontent.com/{repo['full_name']}/{repo['default_branch']}/docs/images/cinematic-world/previews/downtown-day.webp"
    elif event_name == "pull_request":
        item = event["pull_request"]
        title = f"🔀 PR #{item['number']} · {item['title']}"
        description = item.get("body") or "A pull request is ready for review."
        color = 0x2EA44F
        label = "View pull request"
        image = None
    elif event_name == "push":
        commits = event.get("commits") or []
        if not commits:
            commits = [event["head_commit"]] if event.get("head_commit") else []
        title = f"🛠️ ViceWalker · {len(commits)} new commit{'s' if len(commits) != 1 else ''}"
        description = "\n".join(
            f"`{c['id'][:7]}` {c.get('message', '').splitlines()[0][:180]}"
            for c in commits[-15:] if c.get("id") and c.get("message")
        ) or "Main branch updated."
        item = {"html_url": event.get("compare") or f"https://github.com/{repo['full_name']}/commits/main"}
        color = 0x5865F2
        label = "View changes"
        image = None
    else:
        raise ValueError("Unsupported event")

    # Reserve space for the link and keep within Discord's embed limits.
    description = description.strip()
    if len(description) > 3500:
        description = description[:3499] + "…"
    description += f"\n\n[{label}]({item['html_url']})"
    embed = {
        "title": title[:256],
        "url": item["html_url"],
        "description": description,
        "color": color,
        "footer": {"text": repo["full_name"]},
    }
    if image:
        embed["image"] = {"url": image}
    return {"allowed_mentions": {"parse": []}, "embeds": [embed]}


def main():
    event_name = os.environ["GITHUB_EVENT_NAME"]
    test_channel = os.environ.get("ANNOUNCEMENT_TEST_CHANNEL") if event_name == "workflow_dispatch" else None
    if test_channel:
        event_name = test_channel
    url = (os.environ.get("PR_WEBHOOK_URL") if event_name in ("pull_request", "push")
           else os.environ.get("RELEASE_WEBHOOK_URL"))
    url = url or os.environ.get("COMMUNITY_WEBHOOK_URL")
    if not url:
        print("No community webhook configured; announcement skipped.")
        return
    if not url.startswith("https://"):
        raise ValueError("Webhook must use HTTPS")
    if test_channel:
        payload = {"allowed_mentions": {"parse": []}, "embeds": [{
            "title": "ViceWalker notification test",
            "description": f"The {test_channel} notification channel is connected.",
            "color": 0x5865F2,
        }]}
    else:
        with open(os.environ["GITHUB_EVENT_PATH"], encoding="utf-8") as f:
            payload = embed_payload(event_name, json.load(f))
    request = urllib.request.Request(
        url, data=json.dumps(payload).encode("utf-8"),
        headers={"Content-Type": "application/json", "User-Agent": "ViceWalker-Announcements"},
        method="POST",
    )
    # Avoid logging the webhook URL, including on HTTP errors.
    try:
        with urllib.request.urlopen(request, timeout=30) as response:
            print(f"Announcement delivered ({response.status}).")
    except Exception:
        raise RuntimeError("Webhook delivery failed; check the configured secret and endpoint.") from None


if __name__ == "__main__":
    main()
