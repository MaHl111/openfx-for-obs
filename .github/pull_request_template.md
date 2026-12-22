<!-- Translation? Use the translation template instead: add ?template=translation.md to this page's URL. -->

## What does this change?



## Type

<!-- Tick one. Please also start the PR title with it, e.g. "feat(blur): add spin type". -->

- [ ] `feat` new filter, option or behavior
- [ ] `fix` bug fix
- [ ] `perf` faster, same result
- [ ] `refactor` code change without behavior change
- [ ] `docs` README, credits
- [ ] `build` / `ci` CMake, buildspec, GitHub Actions
- [ ] `chore` anything else

## Checklist

- [ ] Builds without warnings (see README → Building)
- [ ] Tested in OBS (version: ___ , OS: ___ )
- [ ] Shader changes: `python build-aux/check-effects.py "data/effects/*.effect"` passes (Windows)
- [ ] Code is formatted with clang-format 19
- [ ] New UI text is added to `data/locale/en-US.ini`
