# Long-term support

The LTS version is for users who need a stable viewer more than new features.

| Allowed in the LTS branch | Not allowed |
|---|---|
| Fixes for security problems, crashes, hangs and lost data | New features, formats, commands and settings |
| New versions of the image libraries that fix such problems | Changes of the look, of defaults and of keyboard shortcuts |
| Fixes needed for new Windows versions | Refactoring and "while we are here" changes |

Rules for every change in the LTS branch:

1. The problem is reproduced first, and a check that fails without the fix is added to `extras/scripts/smoke-test.ps1`.
2. The build must be green, including the job `damaged-images` (memory errors with damaged files).
3. If a library has no version with the fix yet, only the fix is taken over as a patch in `extras/vcpkg-ports`.
   The first lines of its `portfile.cmake` say when the patch can be removed.
4. After an update of the image libraries, the workflow `Speed` (started by hand) must not show a slower format. It compares
   the last successful build with the version this fork is based on. libwebp 1.6.0 was much slower than before because of
   a build problem that no other test can find.
5. INI files, key maps and the parameter database of older LTS versions keep working.

The workflow `Library updates` checks every week if the image libraries have newer versions, and fails if they have.
Whoever maintains the branch then decides if the update contains fixes. Without somebody who does this, the
version is not supported, whatever its name is.

# Reporting a vulnerability

Please use "Report a vulnerability" on the Security page of the repository, not a public issue. Attach the image file
if possible.
