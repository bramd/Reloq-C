# Language feedback site: design

Status: proposal, 23 December 2026. The site is not built yet. First language: Dutch.

## Goal

Native speakers listen to samples, say what is wrong, and suggest a better
pronunciation or a rule. Developers get data they can apply to the language
module and test against later builds.

The Persian test round ([#49](https://github.com/hozosch/Reloq-C/issues/49))
shows what to fix. One main tester and one developer worked through a long
thread. Time went into finding out which build was tested, whether an older
report still applied, and how to describe a sound in writing.

So the site is designed for a handful of dedicated testers and frequent
builds, not for a large anonymous crowd.

## Recommendation

- Phoenix with ordinary server-rendered pages and forms, and SQLite.
- The existing engine runs on the server in a small separate C program. It
  returns WAV; the browser only plays audio.
- Each judgement is tied to the exact build and the exact audio.
- Suggestions can be heard before they are sent.
- Results are exported as `.dic` lines and regression cases. A developer
  decides what goes into the module; the site never changes the engine.
- Start by invitation only.

## What testers can do

### 1. Judge samples

One sample per page, in this order:

1. Heading, such as "Sample 3 of 20".
2. Audio player. There is no autoplay, because it would talk over the screen
   reader.
3. The text, marked `lang="nl"`. It follows the audio so that testers can
   listen before their own synthesizer reads the text.
4. "How does this sound?": Good, Understandable but not right, or Wrong.
5. Optional: what is wrong (a sound, stress, length, melody, word boundary,
   number or abbreviation, other), which word, and a comment.
6. "Save and next", "Skip" and "Suggest a better pronunciation".

Some samples have two versions: two pronunciations from the same build, such as
two forms of *ui* in *huis*, or the same text from two builds. The page offers
version 1 and version 2 in random order. The choices are "1 is better", "2 is
better", "No difference" and "Both wrong". The page does not say what differs
or which build is newer.

Direct comparison is used because
[Google's comparison of MOS and AB tests](https://research.google/pubs/mos-vs-ab-evaluating-text-to-speech-systems-reliably-using-clustered-standard-errors/)
found AB tests more reliable for comparing systems. The
[guidelines by Cooper et al.](https://arxiv.org/html/2503.03250v2) call
"naturalness" under-specified, so the questions here are concrete.

### 2. Try your own text

The tester enters text, listens, and uses the same verdict form. This covers
problems that a respelling cannot express, such as version numbers, quotation
marks or mixed Dutch and English. The text is stored as a tester's sample. A
developer can add it to the set that others judge.

### 3. Suggest a pronunciation

The tester picks or enters a word, optionally in a sentence, and chooses:

- **Respell it (default).** "Write it the way it should sound." This is how
  the German dictionary already works: `Soest` becomes `Sohst`.
- **Phonemes (advanced).** The field starts with the current phonemes and has
  a list of the language's symbols, each with an example word.

"Listen" plays the current and the suggested version. If the audio is
identical, the page says so. "Send" stores what was heard.

### 4. Suggest a rule

A rule is a structured description, not code:

- the spelling it concerns;
- where: start, middle or end of a word, anywhere, or a described context;
- how it should sound, as an example word that already sounds right or as
  phonemes;
- at least three words that follow it;
- known exceptions.

The page plays the current pronunciation of every example, so the tester can
see whether the rule is already covered. A developer implements accepted
rules. The examples and exceptions become regression cases.

### 5. Follow up

"My feedback" lists each item as new, accepted, fixed in a build, or declined
with a reason. A fixed item gets a "Listen again" link.

The site hears only what the engine makes of a text. Typing echo, character
navigation and punctuation levels depend on the screen reader. Problems with
those still belong in GitHub Issues.

## What developers can do

- Add samples and register builds.
- Review a list grouped by word and topic. Items reported by most testers come
  first. Netherlands and Flanders are shown separately.
- Accept, decline or merge items, with a note.
- Compare two builds: which samples changed, and which accepted cases now
  differ from their expected phonemes.
- Export.

Three testers from the same region agreeing is a useful working threshold for
"ready to apply". It is a sorting aid, not a statistical claim.

## Accessibility

Most testers will use a screen reader, so this is a core requirement.

- Native `<audio controls>`, `<fieldset>`, radio buttons and `<button>`.
- Every action works by keyboard. No custom single-key shortcuts, because they
  conflict with browse mode.
- After saving, the next page loads normally and has its own title and
  heading. No live updates move content or focus.
- Errors appear in a summary that receives focus, and beside the field.
- Speed is chosen from slow, normal and fast. The engine renders each one, as
  users will hear it, rather than the browser stretching the audio.
- Interface in Dutch and English through Gettext.
- Check with NVDA and VoiceOver before inviting testers.

Core of the judging page:

```html
<main>
  <h1>Fragment 3 van 20</h1>
  <audio controls preload="auto" src="/audio/4f0c…" aria-label="Fragment 3"></audio>
  <p lang="nl">De hond ligt in de tuin.</p>
  <form method="post" action="/judgements">
    <fieldset>
      <legend>Hoe klinkt dit?</legend>
      <label><input type="radio" name="verdict" value="good" required> Goed</label>
      <label><input type="radio" name="verdict" value="off"> Verstaanbaar, maar niet goed</label>
      <label><input type="radio" name="verdict" value="wrong"> Fout</label>
    </fieldset>
    <!-- optional: problem, word, comment -->
    <button>Opslaan en volgende</button>
  </form>
</main>
```

## Architecture

```text
browser -> Phoenix -> SQLite
                   -> WAV cache on disk
                   -> renderer process -> libreloq_eci.so for one build
```

### Stack

| Option | Assessment |
| --- | --- |
| **Phoenix, controller pages** | Recommended. It is the preferred stack, and `mix phx.gen.auth --no-live` supplies accounts with magic-link login. Forms do not need a socket. |
| Phoenix LiveView | Possible, but none of these pages needs live updates. Reconnects and page patches add screen-reader cases to test. |
| Python | Its real advantage is that the repository already calls the engine through `ctypes`. That matters less because the engine should run in its own process. |
| webMUSHRA or BeaqleJS | Suitable for fixed listening experiments. They do not cover suggestions, live rendering, review or export. |
| Engine as WebAssembly | Saves server work, but sends the whole engine to every visitor. See "Licensing". |
| GitHub issues | No hosting needed, but this is the process that proved hard to track in #49. |

### Renderer

A small C command-line program, to be added next to the other tools:

```text
reloq-render <language> <voice> <speed> text|phonemes <input> <output.wav>
```

It writes the WAV file and prints the phonemes. Phoenix calls it with
`System.cmd` and an argument list, never through a shell, and wraps it in
`timeout`. A crash or endless loop then ends one render instead of the site.
Do not load the engine into the Erlang VM as a NIF.

No existing tool does this: `tools/reloq_speak_wav.c` only covers the early
German prototype.

### Measurements

The current engine was built and probed on x64 Ubuntu 24.04 in WSL, using
German because Dutch does not exist yet.

| Check | Result | Consequence |
| --- | --- | --- |
| Synthesis of a word or short sentence | 1 to 7 ms | Render on request. |
| New process, load, phonemes and synthesis | about 27 ms on average over 50 runs | One process per render; no worker pool. |
| Same input rendered twice | identical audio | Cache by input and compare builds by audio hash. |
| `` `[.1fagt] `` instead of `` `[.1fogt] `` | different audio | Suggested phonemes can be played. |
| `` `[.1fogt] `` and `` `[.1fokt] `` | identical audio, both read back as `fokt` | Store the phonemes the engine returns. |
| Invalid `` `[.1Zqqq] `` | success code, but the characters are read aloud | A success code does not validate phonemes. |
| Bracketed phonemes with tags switched off | **still spoken as phonemes**, although the phoneme output spells them out | Switching tags off does not make text safe. |
| Clean build with 16 threads | 2 min 36 s, 54 MB library | Build elsewhere, not on a small web server. |

### Input rules

- Plain text: at most 300 characters. Remove control characters and every
  backtick. Do not rely on the engine's tag setting.
- Text goes in as UTF-8 through `eciAddTextUtf8`; `eciAddText` expects the
  language's code page. The measurements used ASCII only, so test *zeeën* and
  *€ 2,50* when building the renderer.
- Phonemes: one word at a time. Allow only the language's symbols, and add the
  `` `[ `` and `]` on the server. Accept the input only if the phoneme output
  contains exactly one bracketed group. Run this check with `eciInputType=1`;
  with 0 the output spells out valid phonemes too. The invalid example above returns many.
- Free text requires login and has a limit per user.
- Run the renderer as an unprivileged user without network access, with memory
  and time limits.

### Builds

A build is a directory containing the renderer and its library, identified by
the source commit. CI or a developer's machine builds it; an admin task
registers it. Keep the current and previous builds, plus any still referenced
by an open comparison. The database keeps each version's
commit and audio hash after a build is removed.

When a new build is registered, every active sample is rendered. Only samples
whose audio changed return to testers.

## Data

| Table | Main fields |
| --- | --- |
| `users` | email, optional display name, region, native speaker, contribution terms accepted, admin |
| `builds` | language, commit, label, path, active |
| `samples` | language, text, topic, source, optional submitting user, active, expected phonemes |
| `versions` | sample, build, input kind (text or phonemes), input, phonemes returned, audio hash |
| `judgements` | user, version A, optional version B, preference, speed, verdict, problem, word, comment |
| `suggestions` | user, optional sample, kind (respelling, phonemes, rule), word, value, phonemes returned, build, audio hash, rule details, status, note, fixed in build |

The topic is a plain text field. A second language needs another language code,
samples and phoneme list, but no new tables.

### Export

- **Dictionary lines:** word, tab, replacement, in the existing `.dic` format
  and the language's code page. Characters that do not fit are reported,
  not dropped.
- **Regression cases (JSON Lines):**

  ```json
  {"language":"nl-NL","text":"hond","expected":"[phonemes]","topic":"final-devoicing","suggestion":123,"agree":{"NL":3,"BE":1},"build":"<commit>"}
  ```

  This includes samples that testers agree sound good, with their current
  phonemes, so that later changes do not break them.
- **Rules (JSON Lines):** the structured fields, with examples and exceptions.

Exports contain no email addresses or display names. Prefer a general rule
over a dictionary line when several accepted words show the same pattern.

## Dutch pilot

The Dutch module session has tested feasibility and proposes a Catalan-style C
frontend on a copy of the German module, with language ID `0x000c0000`. No
module exists yet and the approach has not been approved. Explicit German-style
phonemes already work under the Dutch ID in its probe, so listening can start
before Dutch text rules exist.

**Round 1: sounds.** Mostly comparisons between two versions, ordered by how
much the answer changes the module:

| Question | Example words | What it needs |
| --- | --- | --- |
| Final *-er*: vocalised as in German, or with r | water, Nederland | Approximation now; the real Dutch form needs an engine change |
| *w*: `v` or `w` | water, wie | Ready |
| *ij/ei*: `Ej` or `'aj'` | ijs, trein | Ready |
| *ui*: is `'OE'j` right | huis, tuin | Ready as a single sample |
| *g* and *ch*: `x` or `g`, and should they differ | goed, acht | Ready |
| *p, t, k*: with or without aspiration | pak, tak, kat | Two engine builds |
| *r* | rood, vraag | Ready as a single sample; alternatives untested |
| Final *-en*: with or without n | lopen, praten | Phonemes; not yet tested |
| Melody | statements, yes/no questions, lists | Two engine builds for the contour |

"Ready" means the Dutch probe produced the sound, or different audio for the
two versions. Nobody has judged the quality yet.

The engine currently turns every tested final `@r` into the vocalised German
`R`. Until that changes, `` `[.1va.0tEr] `` and `` `[.1va.0t@.0r@] `` keep the r,
but neither is exactly *water*. Tell testers that these are approximations.

**Round 2: text rules,** once the frontend exists. About 100 short samples:

| Topic | Examples |
| --- | --- |
| Final devoicing | hond / honden, heb / hebben |
| Stress | voorkomen (both meanings, in sentences), kantoor |
| Compounds | bommelding, zeeën, stadhuis, massagebed |
| Loanwords | bureau, garage, computer |
| Numbers, dates and money | 21, 1e, 23-12-2026, € 2,50 |
| Abbreviations and clitics | btw, NS, m.a.w., 's avonds, zo'n |

A native speaker should check both word lists. The module targets
Netherlands Dutch. Flemish judgements remain useful, but should not be averaged
into it.

Accepted exceptions go to the module as `.dic` lines (proposed file
`NLDmain.dic`). General rules are written in C from the submitted context,
examples and exceptions.

## Licensing and privacy

- **Engine:** the project states that parts of the engine data are derived
  from IBM and ETI material and are not covered by its licence
  ([NOTICE](../vendor/openevv61/NOTICE),
  [#81](https://github.com/hozosch/Reloq-C/issues/81)). Rendering on the server
  avoids distributing the engine to visitors, but a public site still offers
  its output. Discuss this with the maintainer before opening the site to
  everyone. This is not legal advice.
- **Contributions:** testers agree to publish suggestions under CC0, like the
  [community dictionaries](../data/community/LICENSE.md), and not to copy from
  dictionaries or other protected sources.
- **Seed data:** [WikiPron](https://github.com/CUNY-CL/wikipron) has Dutch
  pronunciations from Wiktionary, whose data has separate licence terms. Check
  these before using it for anything that ships.
- **Personal data:** store an email address, region and native-speaker answer,
  and nothing else about the person. Deleting an account removes these and
  leaves anonymous feedback. Do not log submitted text with IP addresses.

## Build order

1. **Renderer:** the C program, with tests for the input cases measured above.
2. **Judging:** login, samples, builds, the judging page, comparison of
   two versions, own text and JSON export. This is enough for round 1.
3. **Pronunciations:** respelling and phonemes with playback, review and `.dic`
   export.
4. **New builds:** return only samples with changed audio, and "Listen again".
5. **Rules:** the structured rule form.

Evaluate after step 2 with two or three testers before building the rest.

## Deployment

One Docker image that runs on a home server or on Fly.io. Start from the
Dockerfile that `mix phx.gen.release --docker` creates. It uses Debian and runs
as an unprivileged user.

- **Image:** the web app only. It contains no engine, so a new engine build
  does not require a new image, and publishing the image does not distribute
  the engine.
- **`/data` volume:** `feedback.db`, `builds/<commit>/` and `cache/`. The audio
  cache can be deleted at any time.
- **Engine builds:** compiled in a separate builder container on Ubuntu 22.04,
  for the server's processor type, then copied to `/data/builds` and registered.
- **Migrations:** run when the container starts, because the volume is not
  available while the image is built.
- **Settings:** host name, secret key and SMTP details as environment
  variables. Magic-link login needs working outgoing email.
- **HTTPS:** a reverse proxy on the home server; Fly.io's proxy there.
- **One instance only.** SQLite and the cache are local files, so do not scale
  to several containers.
- **Backup:** a daily copy made with SQLite's backup command, stored elsewhere.
  Copying the live database file can produce a damaged backup.

The home server is the simpler start for an invited group. Moving to Fly.io
later means copying `/data`, adding a `[mounts]` entry to `fly.toml` and
changing the settings.

Keep the web app in its own repository, because its dependencies and releases
are separate from the engine. The renderer belongs in this repository because
it follows the engine's API.

## Left out for now

- **Voice recordings from testers:** useful as references, but they are personal
  data and need consent, storage and moderation.
- **Running user-written rules:** needs a rule language the engine lacks.
- **Public discussion, points and rankings:** the pilot does not need them.
- **Automatic changes to the engine:** a person reviews every change.

## Decisions

Made on 23 December 2026:

1. The site starts by invitation only.
2. The Dutch module targets Netherlands Dutch.
3. The site ships as a Docker container for a home server or Fly.io.

Open: whether the Dutch module will be based on a copy of the German module.
Round 1 depends on this. The site itself can be built and tested with German.
