# jasmin-skill — Jasmin skill for AI coding agents

An [Agent Skill](https://agentskills.io) that teaches AI assistants to write,
debug, optimize and verify **Jasmin** code — the language for high-assurance,
constant-time cryptography — with a focus on the **Arm Cortex-M4** backend.

It was built from hands-on work on the *Engineering Cryptographic Software*
course (Jasmin 2025.06, STM32F4 Discovery board): every error message in
`references/errors.md` was actually hit and fixed, and every example compiles,
passes its tests and passes `jasmin-ct`.

```
skills/jasmin/
├── SKILL.md                  # entry point: workflow + the 10 arm-m4 rules
├── references/
│   ├── syntax.md             # language cheat sheet
│   ├── arm-m4.md             # registers, addressing, immediates, cycle costs
│   ├── errors.md             # compiler/assembler/checker errors → fixes
│   ├── constant-time.md      # jasmin-ct, #[ct] annotations, masking
│   ├── patterns.md           # ARX, big-number field arithmetic, ECC
│   └── testing.md            # qemu testing, cycle estimates, tooling
└── examples/
    ├── sum.jazz              # pointer walking + unrolling
    ├── cmov.jazz             # constant-time conditional move
    ├── cmov_leaky.jazz       # the same, leaky on purpose (jasmin-ct rejects it)
    ├── add256.jazz           # 256-bit add with an ADDS/ADCS carry chain
    └── test.c                # host test harness (qemu-arm)
```

The format is plain Markdown with a YAML header (`name`, `description`), so
it is readable by any tool that supports the Agent Skills format — and by
any human.

## Get it

```sh
git clone https://github.com/3dcodex/jasmin-skill
cd jasmin-skill
```

All paths below are relative to this repository.

## How to use it

### Claude Code (CLI, desktop, web)

Copy the folder into a skills directory:

```sh
# for all your projects
mkdir -p ~/.claude/skills && cp -r skills/jasmin ~/.claude/skills/

# or only for one repository (commit it so your team gets it too)
mkdir -p .claude/skills && cp -r skills/jasmin .claude/skills/
```

Claude loads it automatically whenever you work on `.jazz` files or mention
Jasmin / `jasmin-ct`. You can also call it by name: `/jasmin`.

### Claude apps (claude.ai, desktop, mobile)

Zip the folder (`SKILL.md` must be inside the top folder of the zip):

```sh
cd skills && zip -r jasmin.zip jasmin
```

Then upload `jasmin.zip` under **Settings → Capabilities → Skills** (if your
plan / organization allows custom skills).

### Claude API (Agent SDK / Skills API)

Upload the folder as a custom skill and reference it in your requests, or put
it in `.claude/skills/` of the project your Agent SDK agent runs in.

### Other AI agents that support skills

Many agents read the same `SKILL.md` format. Copy `skills/jasmin` into the
agent's skills folder, for example:

| Agent | Where to put the folder |
|---|---|
| OpenAI Codex CLI | `~/.codex/skills/jasmin` (or `.codex/skills/` in the repo) |
| GitHub Copilot (coding agent / VS Code) | `.github/skills/jasmin` in the repo |
| Gemini CLI, Cursor, others | the tool's skills folder — check its docs for "Agent Skills" / `SKILL.md` |

Exact paths change between versions; check your tool's documentation.

### Agents without skill support

Point the agent at the files directly, e.g. add this to `AGENTS.md`,
`CLAUDE.md`, `.cursorrules` or a system prompt:

```
When working with Jasmin (.jazz) code, first read skills/jasmin/SKILL.md
and follow it; open the files in skills/jasmin/references/ as it directs.
```

## Try the examples

```sh
cd skills/jasmin/examples
for f in sum cmov add256; do jasminc -arch arm-m4 -o $f.s $f.jazz; done
arm-linux-gnueabihf-gcc -mthumb -static test.c sum.s cmov.s add256.s -o test
qemu-arm ./test                       # PASS
jasmin-ct --arch arm-m4 cmov.jazz     # no output = constant time
jasmin-ct --arch arm-m4 cmov_leaky.jazz   # reports the leak
```

## Note for students

The skill contains techniques and generic examples, not solutions to any
course assignment. If you use it for coursework, follow your course's rules
on declaring AI assistance and make sure you can explain every line you hand in.

## License

MIT — use it, improve it, send pull requests.
