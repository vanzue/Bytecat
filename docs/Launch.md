# Bytecat 0.23.0 · Meet your tiny coworker

[Release notes](Release-0.23.0.md) · [Store listing](StoreListing.md) · [Generate artwork](Development.md#launch-media) · [Acceptance checklist](../tests/Acceptance.md)

## The promise

**A little cat that lives in your computer.**

Start with someone who spends hours typing on Windows and has never gone looking for a system monitor. They should understand the appeal before a graph appears. For someone upgrading from 0.21.3, put **“Click the tray cat for your charts”** in the first paragraph of the release notes.

| Job | What people should see | What to say |
| --- | --- | --- |
| Get noticed | The cat types when you do. No logo animation or settings tour first. | “You type. Paws tap.” |
| Get remembered | A high five leaves a star. On a later day the same star is between the cat's ears. | “Yesterday my desktop cat gave me a star. Today it wore it.” |
| Give a reason to keep it | A single tray click reveals the monitor. A second click puts it away. | “A little company when you work. PC stats when you want them.” |
| Invite a reply | One illustrated postcard, not a screenshot of someone's workspace. | “What did your cat bring you?” |

The star belongs to the example cat. Other cats may bring a clover, a fish or yarn. No claims of unique cats, conversations, emotion detection or remembering what people wrote. The app remembers a few local events, not a history of the user's day.

## The launch film

`dist/Bytecat-Tiny-Coworker.mp4` · 12 seconds · vertical 1080 × 1920 · silent, captioned. Use the same cat throughout. The first three shots also make the [README loop](tiny-coworker.gif).

| Time | Native preview | Caption |
| --- | --- | --- |
| 0–2.4 s | Transparent cat, paws already tapping | You type. Paws tap. |
| 2.4–4.8 s | High five, first star on the ground | A high five. A tiny gift. |
| 4.8–7.2 s | Lamplight, star between the ears; explicit time cut | The next day, a familiar star. |
| 7.2–9.6 s | Compact monitor with sample values | PC stats, one click away. |
| 9.6–12 s | Back to the cat, then a smile | A little company. No chores. |

This is a scripted native demonstration, not a live desktop recording. Keep the preview and time-cut labels. If filming the coffee scene separately, show the pause after a long session or label it a preview. Do not suggest that stopping for a second always brings coffee.

## Copy to use after the matching build is available

**GitHub title**

> Bytecat 0.23.0 — Meet your tiny coworker

Use [the release body](Release-0.23.0.md) and attach the two verified EXE installers and their checksums. Keep the source snapshot and local MSIX preview out of the installer list.

**X / Bluesky**

> Yesterday my desktop cat gave me a star. Today it wore it.<br>
> Bytecat taps along as you type and keeps your PC stats one click away. Free for Windows 11. No account, no chores.<br>
> https://github.com/vanzue/Bytecat/releases/tag/v0.23.0

**Shorts / Reels**

> My tiny coworker brought me a star. Watch what happens the next day.<br>
> Bytecat for Windows 11 · Native preview, time compressed. What did your cat bring you?

Pin the verified download link in the description. Keep the cat and the payoff visible behind the vertical platform controls.

**Windows and desktop customization communities**

> I built a Windows 11 desktop cat that types along with me. I've been trying to make it feel familiar without giving anyone another thing to look after. One cat hesitates before a high five; another jumps twice. If you want the performance panel, click the tray cat. Click again and it's gone.<br>
> I’d love to know: would you keep the transparent cat or give it a window seat? And when would you hide it?

Post as the developer, only where self-promotion is welcome. Include a real desktop-scale image alongside enlarged artwork. For a developer forum, lead with the implementation instead: “How I drew a desktop cat in native C++ without a web runtime.” Link to `host/WindowSeat.h` and `host/Layer.h`, not an unverified benchmark.

## Local readiness check · 0.23.0

**Decision: feature complete for an RC; hold the stable announcement.** These checks describe one local candidate, not a public release or a certified Store package.

- Verified both unsigned setup programs with `--verify`. Extracted each embedded MSI and cabinet without installing. Both executables and all three pixel files matched the staged binaries and assets. Installer integrity checks do not run the upgrade path.
- The native companion and isolated startup tests passed on this Windows on Arm machine with ARM64 and emulated x64. Both also passed the monitor suite, including 3,200 reaction frames and 2,592 layouts. The running app occupied the global shortcuts, so these runs do not prove hotkey registration. No physical x64 PC was tested here.
- The local Store preview, version 1.23.0.0, packed, unpacked and verified both architectures. Its preview identity cannot be submitted.

**Candidate version rule:** The installers identify themselves as 0.23.0. The setup launcher upgrades older versions but skips a same-version installation. A GitHub prerelease label does not change that. Promote the exact same verified files, or bump the installer version before sending changed files to pilot users.

**Before tagging:**

1. Include all new headers, tests, launch media and related documentation in the commit. Build from a clean checkout. Freeze the installers, recheck the extracted payloads and regenerate checksums and Store pins if the binaries change. Keep the Store script's hash guard intact.
2. On clean Windows 11 x64 and ARM64 accounts, test install, launch, sign-in, exit and removal. Test the normal interactive 0.21.3 → 0.23.0 upgrade with startup both enabled and disabled. A prior silent upgrade attempt to 0.22.0 failed; replacing a running EXE locally does not test Windows Installer. Check that exactly one copy starts and both shortcuts work with no other instance running.
3. Check the [remaining acceptance items](../tests/Acceptance.md), especially an invisible cat at 0% opacity, DPI changes, sleep/resume and sustained resource use. Record exceptions rather than treating untested cases as passes. Keep this a prerelease until the critical paths pass.

## Rollout

1. **Private pilot.** Send the verified candidate to a small group including new users, existing monitor users and both CPU architectures. Ask them to show the readings without a walkthrough, close and reopen the app, then explain what made the cat feel like theirs. Watch for people mistaking the new default for missing charts.
2. **GitHub first.** After the package and upgrade checks, publish the tagged build. Only then change the README preview heading and installer URLs. Check both links from a signed-out browser. If using a prerelease, link to its exact tag, not `/latest`.
3. **Store separately.** Use the Partner Center submission bundle and the four new images. Verify the live Store product installs the companion-first version before making the Store the primary CTA. Until then, route launch viewers to the exact GitHub release.
4. **First ten posts.** Five everyday moments (typing, stretch, music, coffee, welcome), three about identity (a high five, the same gift later, postcards), one about the PC reacting to load and one about the native implementation. Treat this mix as a starting hypothesis, not a quota.

## What would change the plan?

Test a typing opener, the returning-star opener and a stats-first control. Keep length, audience, CTA and destination constant within a channel. Compare first-three-second retention, completions, shares per 1,000 views and download-link clicks per 1,000 views. Compare store visits to acquisitions separately where aggregate data is available; GitHub download counts are not installs. Do not infer retention from the sign-in entry.

Ask pilot users again after a week: “Did you choose to leave it visible? What did you hide? What moment do you remember?” If the star gets views but few clicks, show the real desktop footprint sooner. If people download but hide it, prioritize positioning, distraction and readability over new reactions. Collect voluntary feedback only. Do not publish the 20-second resource sample as a performance guarantee.
