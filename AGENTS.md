# DhunZilla on LYNX — rules for agents

DhunZilla is a fork of LYNX (a C++20 / JUCE 8 DAW, AGPL-3.0). `src/core` is plain C++ without JUCE, `src/engine` is audio
and project logic, `src/ui` is the interface. Core tests are in `tests/tests.cpp` (and `tests/*.inc`).

## Building and testing
Use ONLY this script, from the root of your worktree (never run cmake, ninja or ctest yourself):

    bash $WS/agent-build-kit/loop/tools/lynx_build.sh                      # build
    bash $WS/agent-build-kit/loop/tools/lynx_build.sh --test name1,name2   # build, run tests whose name contains these
    bash $WS/agent-build-kit/loop/tools/lynx_build.sh --all-tests          # build, run everything (before your final commit)

The first build takes a while; wait for it. There is no network and no display.

## Code
* The files are very large. Find places with grep and read only the lines you need.
* Follow the style around your change. Comments say why, briefly; no round numbers or issue numbers of your own.
* User-visible strings go through `tr()`; the test `translations_cover_every_ui_string` checks this.
* Do not change anything about updates, crash reporting, telemetry or the network unless the task says so.

## Git
Work on the branch the task names, commit everything, never push or merge.
