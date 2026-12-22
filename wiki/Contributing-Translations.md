# Contributing translations

Thank you for helping translate **OpenFX for OBS**. Translations are plain text files, so no programming is needed, and everything can be done in your web browser.

## How translations work

- All texts the plugin shows in OBS live in [`data/locale/`](https://github.com/MaHl111/openfx-for-obs/tree/main/data/locale).
- [`en-US.ini`](https://github.com/MaHl111/openfx-for-obs/blob/main/data/locale/en-US.ini) is the English original and the **template** for every other language.
- Each language is one file named after its OBS locale code, for example `sk-SK.ini` (Slovak), `de-DE.ini` (German) or `pt-BR.ini` (Brazilian Portuguese).
- OBS picks the file that matches the language set in **Settings → General → Language**.
- Any line that is missing from a translation simply shows in English, so partial translations are welcome.

Each line looks like this:

```ini
Blur.Type.Gaussian="Gaussian"
```

The part before `=` is the **key**: the plugin looks the text up by it. **Never change keys.** Translate only the text inside the quotes:

```ini
Blur.Type.Gaussian="Gaussovo"
```

## Rules

1. Change only the text between the quotes. Keep the key, the `=` and both quotes.
2. Keep `(OpenFX)` at the end of the five filter names (`Transform3D`, `Blur`, `ColorGrade`, `LayerEffects`, `Lens`). It tells users which filters come from this plugin.
3. Keep the file in **UTF-8** encoding (the default on GitHub and in most editors).
4. A straight double quote `"` inside a text ends it early. Use your language's typographic quotes (`„…“`, `«…»`), or write `\"`.
5. Lines starting with `#` are comments; you don't need to copy or translate them.
6. Short is better: the texts appear as labels next to sliders.

## Option A: in your browser (no git needed)

1. Sign in to GitHub and open the repository.
2. Open `data/locale/en-US.ini`, click **Raw**, and copy all of the text.
3. Go back to `data/locale/`, click **Add file → Create new file**.
   To update an existing language instead, open its file and click the pencil (✏️ **Edit**) icon.
4. Name the file with your locale code, e.g. `sk-SK.ini`, paste the text, and translate the quoted texts.
5. Click **Commit changes…**. GitHub will offer to create a copy of the repository (a *fork*) and a branch for you. Accept.
6. Click **Create pull request**. Before submitting, add `?template=translation.md` to the end of the page address and press Enter: this loads the translation checklist. Fill it in.
7. Use a title like `i18n(sk-SK): add Slovak translation`, then submit.

## Option B: with git

```sh
git clone https://github.com/<your-account>/openfx-for-obs.git   # your fork
cd openfx-for-obs
git switch -c i18n/sk-SK
cp data/locale/en-US.ini data/locale/sk-SK.ini
# translate data/locale/sk-SK.ini
python build-aux/check-locales.py
git add data/locale/sk-SK.ini
git commit -m "i18n(sk-SK): add Slovak translation"
git push -u origin i18n/sk-SK
```

Then open a pull request on GitHub and pick the translation template (see step 6 above).

## Checking your file

Every pull request that touches `data/locale/` runs an automatic check (**Check Locales**). The check fails on:

- a key that is not in `en-US.ini` (usually a typo or a changed key),
- the same key twice,
- a line that is not `Key="Text"`,
- a file name that is not a locale code, or a file that is not UTF-8.

It also reports how many lines are still in English. That is not an error.

You can run the same check yourself with Python 3: `python build-aux/check-locales.py`.

## Testing in OBS (optional)

1. Install the plugin (see the README), then copy your `.ini` file into the plugin's `data/locale/` folder, for example
   `C:\ProgramData\obs-studio\plugins\openfx-for-obs\data\locale\` on Windows.
2. Set OBS to your language and restart it.
3. Add the OpenFX filters to a source and check that the texts fit.

## When English texts change

New or changed features add lines to `en-US.ini`. Run `python build-aux/check-locales.py` to see what your language is missing, add those lines, and open a pull request with the update.
