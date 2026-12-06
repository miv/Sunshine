# Contribute generic changes back to fxgl through pull requests

This amends the read-only rule in [ADR-0001](0001-fxgl-as-second-upstream.md) for fxgl. Changes that are useful to fxgl are offered as pull requests from miv branches. Examples are Windows support for the remote-desktop extensions, fixes to fxgl code, and upstream syncs of the shared protocol fork. Each pull request branch starts from `fxgl/master`, carries one topic, and contains only the commits needed for it. Such a branch may cherry-pick or port miv commits. Once fxgl merges it, the next fxgl merge into miv sees the same change on both sides. Nothing is pushed to fxgl directly; the fxgl push URLs in the miv clones stay disabled.

Changes that only make sense for miv stay out of these branches. These include the miv README section, `CONTEXT.md`, ADRs, the pin to miv/moonlight-common-c, the miv release update check, and the miv version numbers.

Upstream projects (LizardByte/SunshineStream Sunshine, moonlight-stream) stay read-only.

## Considered Options

- Keep fxgl read-only and carry the Windows work only in miv. Every later fxgl merge would then have to re-resolve the same conflicts, and fxgl would keep the bugs found here.
- Open pull requests from the miv `master` branches. Rejected because they contain miv-only changes and the full upstream sync, which fxgl may not want in the same review.
