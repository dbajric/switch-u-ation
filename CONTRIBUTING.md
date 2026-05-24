# Contributing

Thanks for your interest in improving Switch-U-Ation. Contributions of all
sizes are welcome — bug fixes, new device support, documentation, and protocol
findings. Please read the rules below before opening a pull request; a couple of
them are non-negotiable for legal and safety reasons.

## ⚠️ Before anything else: intellectual property rules

This is an **independent, clean-room project**. To keep it that way and to protect
every contributor, **do not submit**:

- Manufacturer **firmware**, firmware dumps, or any disassembly/decompilation of it.
- **Datasheets**, service manuals, internal protocol specs, or other documentation
  that is not publicly authored by you.
- **Source code** copied from a manufacturer, another project with an incompatible
  license, or anything you don't have the right to relicense under Apache-2.0.
- Trademarks, logos, or brand assets used in any way that implies endorsement.

What you **may** contribute:

- Your own original code, under the project's Apache-2.0 license.
- Protocol findings **you obtained yourself through black-box observation** of
  hardware you own (watching the bytes on the wire, measuring signals, etc.).
- References to brand and model names purely for identification/compatibility.

By opening a pull request you confirm that your contribution is your own work (or
properly licensed), contains none of the prohibited material above, and may be
distributed under the project's license.

## ⚠️ Safety

These devices connect to **mains (line) voltage**, which can be lethal. When
testing or documenting:

- Disconnect power at the breaker before opening or wiring any device.
- Don't submit configurations that weaken safety or security defaults (e.g.
  disabling OTA/AP passwords or API encryption) without a clear, documented reason.

## Development setup

The project builds with [ESPHome](https://esphome.io). The quickest path is the
included Docker Compose dashboard:

```bash
cp .env.example .env                       # set dashboard credentials
cp esphome/secrets.yaml.example esphome/secrets.yaml   # set your keys
docker compose up                          # dashboard at http://localhost:6052
```

The dashboard's "Device Builder" feature initializes its own local git repo
inside `esphome/` (`esphome/.git`, config version history) the first time you
open it — that's unrelated to this project's repo, is gitignored, and is safe
to ignore.

Validate a configuration before submitting:

```bash
esphome config esphome/example-squared-switch.yaml
```

Please make sure every example you touch still passes `esphome config`.

CI enforces this checklist: every pull request runs `clang-format --dry-run
-Werror` and `black --check` over the components, checks every tracked file
against [`.editorconfig`](.editorconfig), and runs both `esphome config` and
`esphome compile` over every example (see
[.github/workflows/ci.yml](.github/workflows/ci.yml)).

## Code style

- **C++** follows  the repository [`.clang-format`](.clang-format) (Google base,
  Allman braces, 120-column limit). Run it before committing:

  ```bash
  clang-format -i esphome/components/**/*.{h,cpp}
  ```

- **Whitespace and encoding** for every file come from
  [`.editorconfig`](.editorconfig): UTF-8, LF endings, a final newline, no
  trailing whitespace, spaces not tabs. Most editors apply this automatically
  (some need an EditorConfig plugin). To check the way CI does:

  ```bash
  docker run --rm -v "$PWD:/check" mstruebing/editorconfig-checker:v3.11.1 \
    ec -disable-indent-size
  ```

  `-disable-indent-size` matters: `clang-format` deliberately produces
  left-padding that isn't a multiple of two — one-space `public:`/`protected:`
  labels and continuation lines aligned to an open paren — and without the flag
  the checker reports all of it as errors. `clang-format` is the authority on
  C++ indentation; the `indent_size` settings in `.editorconfig` are there to
  steer editors. Every other rule is enforced normally.

- **Python** (ESPHome codegen) is formatted with
  [Black](https://black.readthedocs.io) at its default settings (88-column
  limit). CI pins the version, so install the same one. Run it before
  committing:

  ```bash
  pip install black==26.10.1
  black esphome/components
  ```

- Keep the Apache-2.0 license header at the top of new source files.
- Prefer `static_cast<>` over C-style casts; name magic numbers as constants.

## Adding or changing protocol behavior

When you add a new frame, command, or signal, document it in
[PROTOCOL.md](PROTOCOL.md) the same way the existing entries are written:

- the full frame in hex,
- which data bytes the checksum covers,
- the direction (device → ESP or ESP → device),
- and a note on how you observed it.

Undocumented protocol changes will be asked to add documentation before merge.

## Pull request checklist

- [ ] No manufacturer firmware, datasheets, or other prohibited material (see above).
- [ ] C++ is formatted with `clang-format` and Python with `black`; license headers
      present on new files.
- [ ] Files match `.editorconfig` (LF endings, final newline, no trailing whitespace).
- [ ] Affected example configs still pass `esphome config`.
- [ ] New/changed protocol behavior is documented in `PROTOCOL.md`.
- [ ] PR description explains **what** changed and **why**, and on which hardware
      it was tested.

## Reporting bugs

Open an issue with your device model, ESPHome version, the relevant config, and
logs (`esphome logs <config>.yaml`). For protocol oddities, include the raw bytes
you observed if you can.

## License

By contributing, you agree that your contributions are licensed under the
[Apache 2.0 License](LICENSE) that covers this project.
