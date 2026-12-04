# MVP Goals

- Automated tests all under 3 seconds
    - Many tests can run headless, with new ecs world if they use ecs (using zox conventions)
    - Any graphics tests, we can boot sdl once and run all of them after
    - Any test using realm data, should use helpers, and make/destroy that data per test instead, testing module logic only
    - Reduce total testing times using void/logic flow instead of game flow
    - In general tests should run from same build though and not reboot the binary every test
- modular engine, faster builds
    - import modules at runtime from core
- finish io for game data
- finish multiplayer
    - host on oracle cloud
- optimized VR builds
    - < 8ms per frame
    - no dips
- steam builds
    - automate steam uploads
    - achievements added

## Focus now
- Bug fixes, tests, small polish and refactors before new content
- Document what exists, so it can be kept up
- A full test run once a week; per module tests while working
- Refactor until a new task fits in a single module
