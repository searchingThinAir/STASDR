# Contributing

Issues and pull requests are welcome.

- **License of your contribution.** A change to an existing file is under that file's
  license (see its header and [LICENSE.md](LICENSE.md)). New files in `cli/`, `packaging/`,
  `tests/` and `.github/` are MIT; new files in `sdk/` or `soapy/` take the license of the
  component they join. By opening a pull request you agree that your contribution is
  licensed this way.
- **Keep notices.** Don't remove or change copyright and license headers. If you add a
  file, start it with its license and copyright, for example
  `SPDX-License-Identifier: MIT` and `Copyright (c) <year> <you>`.
- **No GPL code.** The SDK must stay usable by applications under any license, so code under
  the GPL or AGPL can't be added. `tests/check-licenses.sh` checks this, and CI runs it.
- **`sdk/` and `soapy/`** follow an upstream code base that STA updates from time to time.
  Keep changes there small and focused so that they can be carried forward.

Before you open a pull request, build with `./build.sh` and run `tests/check-licenses.sh`.
