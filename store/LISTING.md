# Store listing

| Field | Value |
| --- | --- |
| Name | Dashhund: Learn Morse Code |
| Category | Games |
| Description | [description.txt](description.txt) |
| Source code URL | https://github.com/CATEIN/dashhund |
| Release notes | First release. |
| Icons | `icon_80.png`, `icon_144.png` |
| Banner | `banner.png`, the same for every platform |
| Screenshots | `screenshots/`, five each for flint (2 Duo), emery (Time 2) and gabbro (Round 2) |

1. Make the GitHub repository public first, so the source link works.
2. In WSL: `bash build.sh`, `pebble login`, then `bash store/publish.sh`. New apps go live
   immediately, with no review.
3. Add `banner.png` for each platform in the Developer Dashboard, under Edit.

For later releases, raise `version` in `package.json`, rebuild, and add the `.pbw` in the
dashboard under New Release. Never change `uuid`: it ties releases and saved progress together.

`python store/build_art.py` redraws the icons and banner (needs Pillow).
