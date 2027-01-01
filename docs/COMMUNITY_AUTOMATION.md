# Community announcements

The Community announcements workflow posts rich embeds when a release is
published or a pull request is opened, reopened or marked ready for review.
It does not post on every commit. Draft releases do not trigger announcements.

In GitHub repository Settings → Secrets and variables → Actions, add an
HTTPS webhook URL as the secret `COMMUNITY_WEBHOOK_URL`. Optionally set
`PR_WEBHOOK_URL` and `RELEASE_WEBHOOK_URL` for separate channels. These
override the shared URL for their respective events.

The endpoint must accept Discord-compatible webhook payloads with embeds.
Check your community platform's webhook support before configuring it.
The URL is a credential. Keep it in Actions secrets and never commit it.

Without a configured secret, delivery is skipped. Fork pull requests do not
receive repository secrets, so their announcements are skipped. No PR code
is executed by this workflow. GitHub may suppress release events created
using its own Actions token; publishing a draft through the GitHub UI or
an authorized user token triggers the event.
