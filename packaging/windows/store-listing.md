# Microsoft Store listing (en-us)

Written by `studio/scripts/msstore_listing.py colorsmith` from the metainfo and `packaging/windows/msstore.json`: change those and run it again, not this file. Pasted into Partner Center by hand (ColorSmith, Store ID 9NKDXVM2KFBN (reserved, not live yet)). Release text rules apply: nothing about accounts, licences, plans or checkout. Every claim is something the Windows build does; what only Linux does is left out by the spec.

## Product name

ColorSmith: Color Picker & Palette Maker

## Short title (up to 50 characters)

ColorSmith: Color Picker & Palette

## Short description (270 characters or fewer)

ColorSmith is a color picker and color palette manager for Windows.

## Description

ColorSmith is a color picker and color palette manager for Windows. Pick a color from the screen, read its hex color code or RGB, HSL, HSV and CMYK values, build a palette, generate a CSS gradient and check the contrast of text, all in one small app for designers, web developers and digital artists.

COLOR PICKER AND EYEDROPPER
• Screen color picker: take the color of any pixel on any of your screens, with a magnifier and its color code beside the pointer
• Color plane: a large hue and saturation plane with a brightness slider beside it
• RGB sliders with number fields for red, green, blue and alpha, for transparent colors too
• Fine steps from the keyboard: change a value by 1, 5, 10 or 25
• Before and after: compare the color you started from with the one you have now
• Random color generator, for when you need an idea

COLOR CONVERTER FOR HEX, RGB, HSL, HSV AND CMYK
• HEX, RGB, RGBA, HSL, HSLA, HSV and CMYK: see the same color in each format and copy it with one click
• Paste any color code: the format is recognised by itself, so hex to RGB or RGB to CMYK takes one paste

COLOR PALETTE GENERATOR
• Palette from an image: extract the main colors of a photo or a design, as many as you ask for
• Your own color schemes: create, rename and switch between as many palettes as you like
• List or grid view: names, HEX, RGB and HSL codes to copy, and the text color that reads best on each
• Find and order colors by name, code, hue or lightness, and drag them into place
• CSS variables: copy a whole palette for your stylesheet, or as plain codes
• Recently picked colors: the last 24 are kept for you
• HTML color names: the standard web colors, ready as a palette
• Import and export palettes as plain text files

CSS GRADIENT GENERATOR
• Linear and radial gradients with as many color stops as you need, at any angle
• Copy the CSS code, one line that every current browser reads
• SVG and PNG export, the image in the size you choose
• Live preview, also full screen, and random gradients to start from

CONTRAST CHECKER FOR ACCESSIBILITY
• WCAG contrast ratio of a text color on a background color, as you change them
• AA and AAA results for normal and large text, with a preview of both
• Hue, saturation and lightness sliders to nudge a color until it passes

MADE FOR DAILY DESIGN WORK
• Keyboard shortcuts for picking, copying and opening every tool; Ctrl+K lists them
• Picks up where you left: the last color, palette, format and window size are remembered
• Light and dark, following your desktop or as you choose, with larger text if you like

## Product features (up to 20, 200 characters each)

1. Screen color picker: take the color of any pixel on any of your screens, with a magnifier and its color code beside the pointer
2. HEX, RGB, RGBA, HSL, HSLA, HSV and CMYK: see the same color in each format and copy it with one click
3. Palette from an image: extract the main colors of a photo or a design, as many as you ask for
4. Linear and radial gradients with as many color stops as you need, at any angle
5. WCAG contrast ratio of a text color on a background color, as you change them
6. Keyboard shortcuts for picking, copying and opening every tool; Ctrl+K lists them
7. Color plane: a large hue and saturation plane with a brightness slider beside it
8. Paste any color code: the format is recognised by itself, so hex to RGB or RGB to CMYK takes one paste
9. Your own color schemes: create, rename and switch between as many palettes as you like
10. Copy the CSS code, one line that every current browser reads
11. AA and AAA results for normal and large text, with a preview of both
12. Picks up where you left: the last color, palette, format and window size are remembered
13. RGB sliders with number fields for red, green, blue and alpha, for transparent colors too
14. List or grid view: names, HEX, RGB and HSL codes to copy, and the text color that reads best on each
15. SVG and PNG export, the image in the size you choose
16. Hue, saturation and lightness sliders to nudge a color until it passes
17. Light and dark, following your desktop or as you choose, with larger text if you like
18. Fine steps from the keyboard: change a value by 1, 5, 10 or 25
19. Find and order colors by name, code, hue or lightness, and drag them into place
20. Live preview, also full screen, and random gradients to start from

## Keywords (up to 7, 40 characters each, 21 words in all)

A tag box under Additional information: type each, press Enter, save, then reload the listing
and check they are all there.

color picker
color palette
hex color
gradient generator
contrast checker
color converter
css gradient

## Other fields

- Copyright and trademark info: (c) 2026 Keshav Bhatt (Ktechpit)
- Developed by: Keshav Bhatt (Ktechpit)
- Website: https://ktechpit.com/USS/public/product.php?slug=colorsmith
- Support contact: connect@ktechpit.com
- Privacy policy (Properties page): https://ktechpit.com/USS/public/privacy.php
- Category (Properties page): Developer tools

## Pictures

<!-- store-pictures:begin -->
Made by `studio/scripts/store_pictures.py` from `packaging/store-pictures.json`; edit the
words there, not here. Files in `dist/screenshots/msstore/`, uploaded in this order with these captions:

1. `01-color-picker.png`: The color picker: sliders, a color plane, the hex color code and a palette with names and codes in one window.
2. `02-contrast-checker.png`: The contrast checker: the WCAG contrast ratio of a text and a background color, with AA and AAA results.
3. `03-gradient-maker.png`: The CSS gradient generator: color stops, angle and a live preview, to copy as CSS or SVG or save as an image.
4. `04-palettes.png`: A color palette for a website as a grid, with the current color as an HSL code.
5. `05-radial-gradient.png`: A radial gradient with four color stops in the Gradient maker.

Partner Center takes one file per upload: add them one at a time, in order.
<!-- store-pictures:end -->

## Notes for a submission

- The package is `ColorSmith-<version>-x64.msix` from the Windows workflow run of the tagged commit.
- Store ID 9NKDXVM2KFBN, name reserved 2026-12-25 (submit within three months, or the reservation ends). The identity in `AppxManifest.xml.in` was checked against the Product identity page. Start and the taskbar show "ColorSmith".
- `runFullTrust` needs its one-line reason in the submission: "A classic desktop (Win32) app."
