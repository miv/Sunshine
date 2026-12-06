# fxgl is a second upstream, integrated by merge, with one shared protocol fork

The remote-desktop extensions come from the fxgl forks of Sunshine, moonlight-qt, and moonlight-common-c, and fxgl is still developing them. All three miv repos track fxgl as a second upstream next to the original projects and take changes from either side with `git merge`, not rebase or cherry-pick. This keeps a common history with fxgl, so later fxgl work arrives as one merge instead of hand-picked patches, and the published miv tags are never rewritten. The host and the client both use the same commit of miv/moonlight-common-c, the protocol fork, so the wire format of the remote-desktop extensions has a single source.

fxgl and upstream are read-only sources. Nothing is pushed to them and no pull requests are opened against them. All work lands only in the miv repos. ([ADR-0002](0002-contribute-to-fxgl-through-pull-requests.md) amends this for fxgl: generic changes are offered as pull requests.)

## Considered Options

- Cherry-pick or rebase the fxgl commits once and maintain them independently afterwards. This gives a linear history, but every later fxgl change has to be ported by hand and the fxgl SHAs are lost.
- Pin Sunshine directly to fxgl/moonlight-common-c. Rejected because fxgl's pin lacks upstream MPEG-2/H.263+ codec negotiation, which this Sunshine already depends on.
