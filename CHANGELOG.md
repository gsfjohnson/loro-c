# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).
This project tracks the pinned upstream `loro` crate version with a fourth
component for binding-level releases (e.g. `1.13.1.2` = the second `loro-c`
release against `loro 1.13.1`).

## [1.21.4.2] - 2026-12-30

- **Fixed: undo aborted on macOS 12.** Since 1.21.4.1, undoing the deletion of
  several movable-list items, among other steps, ended the process with "pointer
  being freed was not allocated" (seen on x86_64). The macOS packages now clear a
  small block's first word before they free it. macOS 15, 26 and 27 were not
  affected. No functions are added or removed, and the pinned `loro` crate is the
  same.
- **Changed: the macOS archive exports only `loro_*`.** An app can now link loro-c
  next to another Rust static library, in either order, even if that library has
  its own allocator. Building loro-c for macOS now needs `llvm-objcopy`; the one
  that comes with Rust is found automatically.

[1.21.4.2]: https://github.com/gsfjohnson/loro-c/compare/v1.21.4.1...v1.21.4.2

## [1.21.4.1] - 2026-12-30

- **Upgrade: pinned `loro` crate `1.19.1` → `1.21.4`** (through 1.20.0 and
  1.21.0 to 1.21.3). Many more malformed updates and snapshots are rejected with
  an error instead of crashing or using very large amounts of memory. Importing
  concurrent text edits is faster. No functions are added or removed, and
  snapshots, updates and JSON updates are readable in both directions between
  this version and loro-c 1.19.1.1.
- **Changed: undo and redo skip steps without effect.** One call to
  `loro_undo_manager_undo` / `loro_undo_manager_redo` (C++: `undo()` /
  `redo()`) now drops the steps that remote edits left with nothing to do and
  performs the first step that has an effect, so it can remove several steps
  from the stack. `on_pop` is called only for the step performed. Before, each
  such step took a call that returned `false`. Text style marks and a few other
  steps cannot be checked in advance and are never skipped, so keep looping on
  `can_undo` / `can_redo`.
- **Changed: undo leaves collaborators' changes alone.** Undo and redo revert
  only this peer's changes that are still in effect. They no longer overwrite a
  map value, movable-list value, text style or tree move that another peer made
  since.
- **Changed: `on_push` runs before subscribers.** For a local edit the undo
  manager's `on_push` listener now runs before container and document
  subscribers, even ones registered first. An application that saves a selection
  in `on_push` should capture it before committing.
- **Changed: `loro_doc_delete_root_container` reports failures.** It returns
  `LORO_ERR_INVALID_ARG` for a container that is not a root, and an error for a
  detached document. Before, it returned `LORO_OK` and did nothing. On success
  it now also deletes the content of the containers nested in the root.
- **Changed: event delivery between threads.** `loro_doc_commit` can return
  before its event is delivered when another thread is inside a callback of the
  document. That thread then delivers the event, also to a subscriber that has
  unsubscribed since.
- **Fixed: a subscriber can use the document during an import.** Exporting,
  editing or committing inside a subscriber called by `loro_doc_import` hung
  forever.
- **Fixed: JSONPath.** A deeply nested filter crashed the process and is now an
  error. `match()` and `search()`, which loro does not implement, return an
  error instead of panicking.

[1.21.4.1]: https://github.com/gsfjohnson/loro-c/compare/v1.19.1.1...v1.21.4.1

## [1.19.1.1] - 2026-11-26

- **Upgrade: pinned `loro` crate `1.17.1` → `1.19.1`** (through 1.18.0 and
  1.19.0). More malformed updates are rejected with an error instead of
  crashing or damaging the document. Imports, snapshots, exports, checkouts and
  undo of large texts and many-peer documents are faster and use less memory.
  Fixes to undo, tree fractional indexes and shallow snapshots. No functions are
  added or removed.
- **Changed: JSON updates keep binary values.** `loro_doc_export_json_updates`
  (C++: `export_json_updates()`) writes a binary value as the string
  `"🦜:binary:<base64>"`, and it is still binary after
  `loro_doc_import_json_updates`. Before, it was written as an array of numbers
  and came back as a list. JSON written by earlier versions is still accepted.
  Earlier versions (loro-c 1.17.1.1 and older) reject JSON that holds the new
  form, so upgrade every peer that exchanges JSON updates first. Binary
  `export` / `import` is unchanged.
- **Changed: `"🦜:binary:"` is a reserved string prefix in JSON values.** A JSON
  string that starts with it, passed to a function that takes a JSON-encoded
  value (`loro_map_insert`, `loro_list_insert`, ...), is stored as binary, and
  is an error when the rest is not valid Base64. Values are still written as
  before: binary is an array of numbers in `*_to_json` output. The typed
  `LoroValue` functions are not affected.
- **Changed: text update reports the real error.** `loro_text_update` and
  `loro_text_update_by_line` return the edit's own error and message when loro
  rejects it, such as a deleted container. Before, every failure was reported
  as "text update timed out". A timeout is still `LORO_ERR_OTHER`.
- **Changed: `loro_doc_attach` and `loro_doc_checkout_to_latest` can fail
  cleanly.** When the latest version cannot be checked out they return an error
  and the document stays detached and usable. Before, they returned
  `LORO_ERR_PANIC`.
- **Changed: a batch import is not all-or-nothing.** When one blob of
  `loro_doc_import_batch` fails on its own, the call fails and what the other
  blobs imported stays in the document. A single `loro_doc_import` still
  changes nothing when it fails.
- **Changed: stricter imports and writes.** An import of conflicting data that
  brings no new ops now fails with an "ID ... has been used" error; it used to
  succeed and drop the data. A local edit or commit is rejected while updates
  that use the document's own peer id wait for a dependency, and in detached
  editing when the peer id already has later ops. Import the missing
  dependency or set a new peer id to recover.
- **Changed: checkout, undo and text deltas.** A checkout to the version a
  detached document is already at keeps it detached. Undo brings a deleted tree
  node back with its own id, and undo history survives a multi-blob
  `import_batch`. Lowering `set_max_undo_steps` drops the oldest steps at once.
  `to_delta` merges adjacent runs whose attributes are equal after an unmark.
- **Changed: smaller behaviours.** A tree keeps its fractional-index jitter
  setting across snapshot import and fork, and each peer draws different
  jitter. A JSONPath root name is read as a literal key.

[1.19.1.1]: https://github.com/gsfjohnson/loro-c/compare/v1.17.1.1...v1.19.1.1

## [1.17.1.1] - 2026-10-22

- **Upgrade: pinned `loro` crate `1.16.2` → `1.17.1`.** Malformed or
  conflicting imports return an error instead of crashing, and a failed import,
  `apply_diff` or `revert_to` leaves the document unchanged. Deeply nested
  documents no longer overflow the stack. Repeated exports no longer grow memory
  until they crash. Shallow snapshots are smaller. Fixes to undo, rich text,
  tree events and shallow-snapshot checkouts.
- **New: save pending updates.** `loro_doc_export_pending_updates`
  (C++: `export_pending_updates()`) exports remote updates still waiting for
  changes they depend on. Snapshots leave these out: save both, and import both
  to restore.
- **Changed: re-imported ops must match.** A binary import now fails when it
  carries ops the document already has with different values. History that went
  through JSON updates does that (binary, very large integers, NaN). Import it
  with `loro_doc_import_with_history_mode` or
  `loro_doc_import_batch_with_history_mode` and `LORO_IMPORT_HISTORY_JSON_LOSSY`
  (C++: `import_with_history_mode()`, `import_batch_with_history_mode()`,
  `ImportHistoryMode::kJsonLossy`).
- **New: decoded-value cache limit.** `loro_doc_set_decoded_value_cache_limit`
  (C++: `set_decoded_value_cache_limit()`). The default is 2048. Raise it to speed
  up repeated reads of a large snapshot; 0 turns the cache off.
- **Changed: undo and redo can return `false` with steps left.** A step that
  remote edits turned into a no-op is used up and reports `false`. Loop on
  `can_undo()` / `can_redo()`, not on the result.
- **Changed: damaged history is reported.** Reads that need a stored change that
  can't be parsed now return `LORO_ERR_DECODE` (or null, for functions that
  return a handle; C++ throws `LoroError`). Before, they panicked
  (`LORO_ERR_PANIC`) or skipped the damaged part. This covers `get_change`,
  `state_vv`, the frontiers/version conversions, JSON update export, cursor
  lookups and change-history walks.
- **Limit:** text and list positions of about 2^30 (1,073,741,822) or more are
  rejected.

[1.17.1.1]: https://github.com/gsfjohnson/loro-c/compare/v1.16.2.3...v1.17.1.1

## [1.16.2.3] - 2026-10-22

- **Faster: `LoroText::to_delta()` takes about half the time.** It no longer
  goes through JSON. Typed map reads (`get_deep_value`, maps nested in values,
  mark attributes) skip JSON too and are about 25% faster. No signature changes:
  rebuild and you get it.
- **Fix: `to_delta()` misread numbers under a comma-decimal locale.** If your app
  set `LC_NUMERIC` to German, French and so on, a `2.5` attribute came back as
  `2.0`.
- **New C API:** `loro_text_for_each_delta` and `loro_value_map_for_each` walk a
  text's segments or a map value's entries through a visitor, with no JSON.
  `loro_map_get_value` (C++: `LoroMap::get_value()`) returns a map's shallow
  value, with child containers as ids. Lists already had it. It is no faster
  than `get` for reading a few keys.
- The pinned `loro` crate is still `1.16.2`.

[1.16.2.3]: https://github.com/gsfjohnson/loro-c/compare/v1.16.2.2...v1.16.2.3

## [1.16.2.2] - 2026-10-09

- **New: prebuilt Android assets.** Each release now includes
  `loro-c-android-arm64-<tag>.tar.gz` (devices, ABI `arm64-v8a`) and
  `loro-c-android-x86_64-<tag>.tar.gz` (emulator, ABI `x86_64`). They are
  static archives with the same layout as the other assets, so
  `find_package(loro)` works with the NDK toolchain file. Unpack one per ABI.
  See the README for the CMake recipe. They are built with NDK r30 and checked
  by linking a test app at API 36 (Android 16). To target API 36 your app
  needs NDK r30 or newer, because r28 and r29 stop at API 35.
- **Fix: Android links failed when building from source.** The installed
  `loroConfig.cmake` and `loro.pc` asked Android apps to link desktop Linux
  libraries (`gcc_s`, `util`, `rt`, `pthread`) that the NDK doesn't have. They
  now list `dl log unwind m c`.
- No API changes. The pinned `loro` crate is still `1.16.2`.

[1.16.2.2]: https://github.com/gsfjohnson/loro-c/compare/v1.16.2.1...v1.16.2.2

## [1.16.2.1] - 2026-09-30

- **Upgrade pinned `loro` crate `1.13.9` → `1.16.2`**, the newest published
  Rust crate (1.16.0 and 1.16.2 are the only releases in between). Cargo.lock
  re-resolved `loro` and `loro-internal` to 1.16.2, and `loro-common` and
  `loro-kv-store` to 1.16.0. `loro-common` changed only in
  `ContainerType::default_value` (`Unknown` now returns `Null` instead of
  panicking), so the `cid:` string format `loro.hpp` parses is unchanged. The
  version marker in its comment is bumped to 1.16.0.
- **New: `UndoManager` pause/resume** (loro-dev/loro#1053), the only public-API
  addition to the `loro` crate in this range. C: `loro_undo_manager_pause`,
  `loro_undo_manager_resume`, `loro_undo_manager_is_paused`. C++:
  `UndoManager::pause()`, `resume()`, `is_paused()`. While paused, local edits
  are not recorded as undo steps (and are not folded into the next recorded
  step), `undo`/`redo` return `false` without doing anything, and a checkout
  does not clear the stacks. Remote imports are still transformed into the
  stacks. Pause around a temporary checkout, such as a read-only history
  preview, and resume once the doc is back at its original version.
- Upstream fixes that reach paths this wrapper exposes:
  - `import_batch` could leave the doc detached (#1066). Changes unlocked by
    an earlier change in the same import are now applied (#1064).
  - `export_snapshot_at` now keeps the history of deleted containers (#1107).
  - Shallow snapshots enforce concurrency boundaries (#1090), pick shallow
    roots as critical versions of the retained history (#1104), and build the
    shallow root state by forward replay (#1091, faster).
  - Text cursors now anchor correctly at non-BMP UTF-16 boundaries (#1103).
  - Subscribing from inside an event callback no longer panics (#1105).
    Before, the FFI panic guard turned this into `LORO_ERR_PANIC`.
  - Rich text: redundant marks are skipped when a range spans several style
    ranges (#1059), styled reads no longer clone the whole style op set
    (#1069), and dead style values are redacted in shallow-snapshot exports
    (#1072).
  - Import replay is faster (#1084, #1098).
- README: the status note no longer lists diff/patch, structured-value
  navigation and the doc-utility/attribution APIs as outstanding. They landed
  with GAPS_PLAN G4–G6.
- Tests: `test_undo` covers pause/resume/is_paused, undo while paused, and
  paused edits not being folded into the next undo step. `test_c_only` covers
  undo/redo stacks surviving a paused checkout round-trip, an unpaused
  checkout still clearing them, and the null-handle fallbacks.

[1.16.2.1]: https://github.com/gsfjohnson/loro-c/compare/v1.13.9.2...v1.16.2.1

## [1.13.9.2] - 2026-09-02

- **Fix: C++ layer dropped every tree diff event when the peer id had bit 63
  set** ([#6]). `detail::JsonParser::parse_number` parsed all JSON integers
  with `std::stoll`, which throws `std::out_of_range` above `INT64_MAX`. Peer
  ids cross the C ABI as bare `u64` JSON numbers, so any doc whose peer was
  >= 2^63 — half of all `LoroDoc::init()` docs, which pick a random 64-bit
  peer — made the tree path step (`{"node":{"peer":…}}`) throw inside
  `loro_conf_subscriber_invoke`, whose catch-all then silently dropped the
  event. Map/list/text events were unaffected, so it presented as a lost
  subscription. The parser now falls back to `std::stoull` on unsigned
  overflow and keeps the bit pattern (all peer consumers already cast back
  to `uint64_t`); negative overflow still throws.
- The same parse path also served `VersionVector::get_missing_span` and
  `VersionVector::diff`, which threw `std::out_of_range` to the caller for
  the same peers (the doc comment called this a precision loss; it was an
  exception). Both now return the full 64-bit peer. Stale note removed.
- `detail::diff_event_from_c` no longer lets a path-parse failure discard the
  whole event: a path that fails to parse is delivered empty, so a subscriber
  still sees the `ContainerDiff` (target, kind, `is_unknown`) rather than
  nothing.
- Tests: `test_subscriptions` now drives a tree create + meta insert on peers
  `1`, `INT64_MAX`, `2^63`, `UINT64_MAX - 1` (`UINT64_MAX` itself is reserved upstream), and a high random value, asserting
  the root subscriber fires and the path node peer round-trips;
  `test_version_vector` covers `get_missing_span` and `diff` at the same
  peers. No prior test used a peer above 99.

[1.13.9.2]: https://github.com/gsfjohnson/loro-c/compare/v1.13.9.1...v1.13.9.2
[#6]: https://github.com/gsfjohnson/loro-c/issues/6

## [1.13.9.1] - 2026-09-02

- **Upgrade pinned `loro` crate `1.13.7` → `1.13.9`** — the newest published
  Rust crate (there is no `1.13.8`; the `loro-crdt@1.14.x`/`1.15.x` GitHub
  releases are the npm/WASM package line, which versions independently and
  still builds on Rust `loro 1.13.9`). No public-API changes in
  `crates/loro/src` between the two tags and the same feature flags
  (`counter`, `jsonpath`), so the C/C++ wrapper surface is unchanged. Two
  upstream behaviour changes land on paths the wrapper exposes:
  - *Snapshot memory/perf* (loro-dev/loro#1049): full snapshot export no
    longer walks and materialises every lazy container, the SSTable block
    cache is byte-capped (4 MiB decompressed per table), snapshot output is
    preallocated exactly, and external snapshot import validates per-block
    checksums up front instead of failing later during lazy reads (a malformed
    snapshot now surfaces as an import error rather than a deferred one).
  - *Import replay fix* (loro-dev/loro#1058): a false-positive "concurrent
    branch" classification in the DAG common-ancestor walk could replay the
    whole history and build diff calculators for every unchanged container on
    import; the LCA walk now tracks the dependency tip per path and diffing is
    limited to containers that actually differ.
  Cargo.lock re-resolved `loro`, `loro-internal`, and `loro-kv-store` to
  1.13.9; `loro-common` stays at 1.13.1, so the version marker in `loro.hpp`
  is unchanged.

[1.13.9.1]: https://github.com/gsfjohnson/loro-c/compare/v1.13.7.2...v1.13.9.1

## [1.13.7.2] - 2026-08-08

- **iOS release assets** ([#5]) — the release workflow now cross-builds three
  single-slice iOS tarballs alongside the host platforms: `ios-arm64` (device,
  `aarch64-apple-ios`), `ios-sim-arm64` (Apple Silicon simulator,
  `aarch64-apple-ios-sim`), and `ios-sim-x86_64` (Intel Mac simulator,
  `x86_64-apple-ios`). Same install-prefix layout as the existing assets, so
  `find_package(loro)` works unchanged (the packaged config is self-contained —
  no Rust/Corrosion at consumer configure time); static archive only, no
  bitcode (deprecated); minimum deployment target iOS 13.0 (14.0 for the arm64
  simulator, rustc's floor for that target). Each job asserts the installed
  archive's architecture and Mach-O platform (device vs simulator) and
  cross-builds the `tests/consumer` project against the install tree as a link
  check. CI gains a build-only `aarch64-apple-ios` cross job guarding PRs.
  Verified downstream (basu, issue #5): compile + link on all three slices and
  a runtime round-trip under the x86_64 iOS-simulator runtime. Follow-ups from
  that verification: the package step now strips the inert `__LLVM,__bitcode`/
  `__cmdline` sections rustup's prebuilt std members carry (never propagated
  by ld64, pure archive dead weight) using `llvm-objcopy` from rustup's
  `llvm-tools` component — Xcode's `bitcode_strip` is broken for object-file
  archives under ld-prime (Xcode 15+); and a known stable-rustc quirk is
  recorded in the workflow: the `x86_64-apple-ios` std objects ship old-style
  `LC_VERSION_MIN_IPHONEOS` load commands (harmless to ld64; not fixable
  without nightly `-Zbuild-std`).
- **Fix: manual (non-Corrosion) builds hard-coded the Windows system-library
  list** — `cmake/BuildRustStaticlib.cmake` and the list baked into
  `loroConfig.cmake` / `loro.pc` assumed the gnullvm Windows target for *any*
  `LORO_USE_CORROSION=OFF` build. Both now key on the cargo target triple
  (falling back to the pinned rustup toolchain name, then host detection) via
  the shared `cmake/LoroSystemLibs.cmake`, so a manual build for Apple/Linux
  targets gets the correct (empty/Linux) list. All existing configurations
  produce identical lists.

[#5]: https://github.com/gsfjohnson/loro-c/issues/5
[1.13.7.2]: https://github.com/gsfjohnson/loro-c/compare/v1.13.7.1...v1.13.7.2

## [1.13.7.1] - 2026-07-22

- **Upgrade pinned `loro` crate `1.13.1` → `1.13.7`** ([#4]) — two upstream
  patch releases (1.13.6, 1.13.7), no breaking API changes and the same feature
  flags (`counter`, `jsonpath`), so the C/C++ wrapper surface is unchanged. The
  upstream fixes land squarely on paths this FFI wrapper exposes: a panic when
  importing an out-of-order update targeting a mergeable child before its
  creating change (previously an `unreachable!`, now buffered as pending — the
  wrapper relied on the `catch_unwind` guard to contain it), a lazy
  snapshot-load deadlock, and an infinite loop in `checkout`'s lamport binary
  search (reachable through `LoroDoc::revert_to`). Also recovers per-op text/map
  editing and snapshot-import performance regressions from the 1.12/1.13
  lazy-snapshot work.

[#4]: https://github.com/gsfjohnson/loro-c/issues/4
[1.13.7.1]: https://github.com/gsfjohnson/loro-c/compare/v1.13.1.3...v1.13.7.1

## [1.13.1.3] - 2026-07-22

- **Fix: `<loro.hpp>` failed to compile under clang + libstdc++** ([#3]) —
  `loro::detail::JsonValue`'s implicit destructor made instantiating
  `std::pair<std::string, JsonValue>` force a completeness check on the
  still-mid-instantiation pair (via the `explicit(...)` condition on
  libstdc++'s pair default constructor), which clang rejects. The destructor
  is now user-declared and defined (defaulted) after the class, breaking the
  cycle; copy/move members are explicitly defaulted so semantics are
  unchanged. GCC, clang + libc++, and MSVC builds were unaffected. CI now
  syntax-checks the public header with clang against libstdc++ to keep the
  combination covered.

[#3]: https://github.com/gsfjohnson/loro-c/issues/3
[1.13.1.3]: https://github.com/gsfjohnson/loro-c/compare/v1.13.1.2...v1.13.1.3

## [1.13.1.2] - 2026-06-22

- **C++ `LoroDoc::revert_to(frontiers)`** — exposes the existing C ABI
  `loro_doc_revert_to` through the C++ `LoroDoc` wrapper. It rewinds the
  document state back to a target `Frontiers` by recording the inverse
  operations as a new change; unlike `checkout()`, the document stays attached
  and the rewind becomes part of history. Throws `LoroError`
  (`LORO_ERR_NOT_FOUND`) for an unknown version.

[1.13.1.2]: https://github.com/gsfjohnson/loro-c/compare/v1.13.1.1...v1.13.1.2

## [1.13.1.1] - 2026-06-18

- **initial releae**
