# Release plan

1. Capture evidence and uncertainties from the public video.
2. Verify frame composition, playback data, editing operations and project round trips.
3. Build the desktop surface and check the sample with live layer changes.
4. Reopen projects and inspect exported pixels, then package locally.

## Release sequence

- 1.1 • Compositing, timeline, dock resizing and recovery. Verify legacy loading and layer math.
- 1.2 • Slots, outfits, colorways and attachments. Verify round trips and facing differences.
- 1.3 • Rigs, keys, interpolation and secondary motion. Verify constraints and render changes.
- 1.4 • Atlas, runtime metadata, batch presets and playground. Verify exported coordinates and events.
- 1.5 • Local AI tools. Verify the adapter and offline operation independently. Check actual model availability.
- 2.0 • Studio workspace, extensibility and automation. Verify final release, protocols and samples.

## Open questions

Which local image and motion models will the user prefer? No configured ComfyUI server was detected during intake.

## Result

All six milestones were built and tested in order. See [release verification](RELEASES.md) for the clean build, package, legacy recovery and protocol checks. Model-specific evaluation and imports in external game editors remain unverified.
