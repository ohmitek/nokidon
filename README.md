# Nokidon <img src="app/nokidon.svg" width="56" align="center" alt="Nokidon logo">

Mastodon app for the Nokia E7 (Symbian Belle, Reborn).

## Structure

- `app/` – the app (Qt/QML, HTTPS: mbedTLS 3.6.8, WebP: libwebp 1.6.0)
- `app/qml/suomi.js` – Finnish texts
- `tests/` – tests on a computer: `./tests/run.sh DIR`
- `build.sh` – builds the `.sis` package in Docker: `./build.sh app`
- `emoji.py`, `roots.py` – make the emoji images and the root certificate list
- `login.py` – login on a computer

## Features

Timelines, images, notifications, conversations, profiles, search, polls, bookmarks, posting with images, replies, likes and boosts. Languages: English and Finnish. Themes: dark and black.

Keys: up/down scroll, R refreshes, N writes a post, I opens notifications, H searches, S saves the open image, Backspace goes back.

## Licence

Nokidon is under the [MIT licence](LICENSE). It includes these parts with their own licences:

- [mbedTLS](app/mbedtls/LICENSE) – Apache 2.0
- [libwebp](app/webp/COPYING) – BSD 3-Clause
- Emojis: [Twemoji](https://github.com/jdecked/twemoji) – CC-BY 4.0, images made smaller
- Root certificates: [Mozilla CA list](https://wiki.mozilla.org/CA) – MPL 2.0, made with `roots.py`

<img src="docs/nokidon-portrait.jpg" height="420" alt="Nokidon in portrait on a Nokia E7"> <img src="docs/nokidon-landscape.jpg" height="420" alt="Nokidon in landscape with the keyboard open">
