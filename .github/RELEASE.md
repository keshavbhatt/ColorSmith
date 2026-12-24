# Releasing ColorSmith

1. Set the version in `CMakeLists.txt`, `include/version.h` and `snap/snapcraft.yaml`, and add the
   notes to `CHANGELOG.md` and `dist/linux/com.ktechpit.colorsmith.metainfo.xml`.
   `tst_changelog` fails while they disagree.
2. `scripts/dev-build.sh --tests`
3. Commit and push to `main`, and try the snap from the edge channel.
4. Tag the commit: `git tag vX.Y.Z && git push origin vX.Y.Z`. The release workflow builds the
   Windows installer and zip and creates the GitHub release, with the notes from `CHANGELOG.md`
   and `packaging/release-install.md`.
5. Release the snap to stable, then update Flathub and the AUR package.

`.github/workflows/snap.yml` builds the snap. It also publishes it (main to edge, a tag to
stable) when the repository has the `SNAPCRAFT_STORE_CREDENTIALS` secret and the variable
`PUBLISH_TO_STORE=true`.
