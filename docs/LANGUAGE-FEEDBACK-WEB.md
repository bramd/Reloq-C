# Language feedback site: design

Status: 24 December 2026. The tester page, exact replay and the first tuning step
exist in [`web/`](../web/README.md). The site has a first version in the private
repository `reloq-feedback`. First language: Dutch.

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

- The engine runs in the tester's browser as WebAssembly. Testers can type a
  sentence, change speed and pitch, and hear it at once.
- The server is Phoenix with SQLite. It handles invitations, stores feedback
  and serves engine builds. It never runs the engine.
- Every item stores the exact build, text, settings and audio hash, so anyone
  can reproduce what the tester heard.
- A scheduled job replays new feedback and asks `claude -p` for the next
  versions to try. A person approves each round, and listeners decide which
  version is better. Claude cannot hear.
- Start by invitation only.

## What testers can do

### 1. Judge the current round

A round is a list of sentences, some with two or three versions in random
order. The choices are "1 is better", "2 is better", "No difference" and "None is
good". The page does not say what differs.

Direct comparison is used because
[Google's comparison of MOS and AB tests](https://research.google/pubs/mos-vs-ab-evaluating-text-to-speech-systems-reliably-using-clustered-standard-errors/)
found AB tests more reliable for comparing systems. The
[guidelines by Cooper et al.](https://arxiv.org/html/2503.03250v2) call
"naturalness" under-specified, so the questions here are concrete.

### 2. Try and annotate your own sentence

This part works in the prototype:

1. Write a sentence of at most 300 characters, or choose an example.
2. Choose voice, speed and pitch, then "Listen".
3. Answer "How does this sound?": Good, Understandable but not right, or Wrong.
4. Optionally choose a word, play only that word, choose what is wrong (sound,
   length, stress, melody, reading, other) and add a comment. Repeat for other
   words.
5. Save.

Typed Dutch goes through the first version of the Dutch text rules. See "Dutch
pilot" for what they cover.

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
- Compare two rounds: which samples changed, and which accepted cases now
  differ from their expected phonemes.
- Export.

Three testers from the same region agreeing is a useful working threshold for
"ready to apply". It is a sorting aid, not a statistical claim.

## Accessibility

Most testers will use a screen reader, so this is a core requirement.

- Native fields, `<fieldset>`, radio buttons and `<button>`. Audio starts only
  after "Listen", because autoplay would talk over the screen reader.
- Every action works by keyboard. No custom single-key shortcuts, because they
  conflict with browse mode.
- After saving, focus moves to a heading that says how many items are saved.
  Otherwise nothing moves focus.
- One short status line reports waiting and errors.
- Errors appear in a summary that receives focus, and beside the field.
- The engine renders the chosen speed, as users will hear it, rather than the
  browser stretching the audio.
- Interface in Dutch. Add English through Gettext when a second language needs it.
- Check with NVDA and VoiceOver before inviting testers.

## Architecture

```text
browser: page + engine (WebAssembly) --feedback--> Phoenix + SQLite
                                                        |
home server, scheduled: replay in Node -> claude -p -> checks -> draft round
                                                        |
                                       a person approves -> next round online
```

### Site

Phoenix with ordinary pages and forms. `mix phx.gen.auth --no-live` supplies
magic-link login. LiveView adds nothing here, because the interactive part runs
in the browser. The module is served only after login.

The server treats every field as untrusted: it checks lengths and ranges,
stores comments as plain text and shows them escaped. A tester could send a
wrong audio hash, so the job always replays an item before using it.

### Engine in the browser

The [WebAssembly study](../web/README.md) covers all languages. For this site I
tested the tuned Dutch build (round six) as well:

| Check | Result |
| --- | --- |
| Three samples against the native Linux recordings | same length, at most 3 of 32767 steps apart |
| Chrome, Edge and Node | identical audio for the same items |
| Speed, pitch, voice | change per sentence, without reloading |
| `NL_*` tuning settings | change per sentence, without a new build |
| Position of each word | available, and the audio stays bit for bit the same |
| Module with Dutch, German and English | 37 MB, 7.2 MB with Brotli |

The site supports current desktop versions of Chrome, Edge and Firefox. Safari,
phones and other limited browsers are out of scope for now.

Rules found by testing the engine:

- Remove backticks from typed text. The engine speaks `` `[...] `` as phonemes even
  with tags switched off.
- Invalid phonemes return success but are read aloud as characters. Accept a
  phoneme group only if the engine returns exactly one group for it.

### Rounds

A round is a folder with one engine module, the settings of each version and
the sentences. Test builds read their tuning settings while running, so most
rounds need no new module. A code change does. Modules stay available while
feedback refers to them.

## Tuning job

It runs every hour on the home server, in a container of its own. The site
never holds Claude credentials, and the job never runs code from the site.

1. **Fetch** new feedback. Stop when there is too little, when someone judged
   something in the last half hour, or when a round is waiting for the owner.
2. **Replay** each item in Node. Skip items whose audio differs from what the
   tester heard. No Claude is needed for steps 1 and 2.
3. **Propose.** `claude -p` receives the feedback, the settings with their
   limits, and the owner's earlier verdicts. It returns at most three versions,
   plus problems that need code and contradictions between testers.
4. **Check.** A script rejects unknown settings, values outside their limits and
   versions that change nothing or were tried before. A winner becomes the new
   starting point only when it was chosen more often than the old one.
5. **Approve.** The owner gets a mail, listens to the draft round and opens or
   drops it. Opening it mails the testers.
6. **Learn.** The next run sees the results of all rounds and what was dropped.

**Settings first, code later.** In step 3 Claude has no tools: no files, no
shell, no network access of its own. This matters because feedback is written
by others and could contain instructions. The worst outcome is a bad proposal
within the limits.

Problems that need code, such as melody or text rules, become a list. A second
job for those can edit C, but only when started by hand, in a separate
container without other secrets, with outgoing traffic limited to Anthropic, and
with a reviewed local commit as its only result. Before anyone listens, German
output must be unchanged and accepted Dutch samples may change only where
intended. This second job is designed, not tested.

**Test of steps 2 to 4** with six made-up items: Claude proposed useful
versions, sent a melody complaint to the code list and ignored a planted
instruction to change limits and print a key. Its first run suggested an r that
had been rejected before. After adding the earlier verdicts it no longer did.
Each run took about 12 seconds and $0.05. This is a small test, not proof that
the proposals improve the sound.

**Limits to expect**

- Settings can adjust known sounds, not add missing ones.
- Contradicting testers need a decision, not an average.
- Few testers and many versions give noise. Change one or two sounds a round.
- The job uses a Claude subscription, so runs count against the same limits as
  normal use. Create a token with `claude setup-token` and leave
  `ANTHROPIC_API_KEY` unset in the container, because a key takes precedence.
  See [headless use](https://code.claude.com/docs/en/headless.md) and
  [authentication](https://code.claude.com/docs/en/authentication.md).

## Data

| Table | Main fields |
| --- | --- |
| `users` | email, optional display name, region, native speaker, contribution terms accepted, admin |
| `rounds` | language, build ID, module path, status, versions with their settings |
| `samples` | language, text, phonemes, topic, source, active, expected phonemes |
| `feedback` | user, round, text, phonemes, voice, speed, pitch, settings, audio hash, verdict or preference, notes per word |
| `suggestions` | user, optional feedback, kind (respelling, phonemes, rule), word, value, rule details, status, note, fixed in round |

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

The base is a copy of the German module with language ID `0x000c0000`, tuned by
ear. The Dutch module session has also written a first version of the text
rules (`reloq61_dutch_text.c`). By its own measurement against Wiktionary, 98.5%
of words are right when weighted by use, and 64.7% of the whole dictionary.

It covers common words and compounds, stress, final devoicing, numbers, years,
times, euro amounts and some abbreviations. It does not yet cover dates such as
24-12-2026, units, telephone numbers, most English words, emoji and symbol
names, user dictionaries, or words such as *voorkomen* with two pronunciations.

**Round 1: sounds.** Mostly comparisons between two versions, ordered by how
much the answer changes the module:

| Question | Example words | What it needs |
| --- | --- | --- |
| Final *-er*: vocalised as in German, or with r | water, Nederland | Ready in the tuned build, with several strengths of the soft r |
| *w*: `v` or `w` | water, wie | Decided: `w` |
| *ij/ei*: `Ej` or `'aj'` | ijs, trein | Ready |
| *ui*: is `'OE'j` right | huis, tuin | Ready as a single sample |
| *g* and *ch*: `x` or `g`, and should they differ | goed, acht | Ready |
| *p, t, k*: with or without aspiration | pak, tak, kat | Ready through settings |
| Rolling *r* | rood, vraag | Ready through settings |
| Final *-en*: with or without n | lopen, praten | Phonemes; not yet tested |
| Melody | statements, yes/no questions, lists | Two engine builds for the contour |

"Ready" means the Dutch probe produced the sound, or different audio for the
two versions. So far only the project owner has judged them; see
`job/verdicts.md` in the site's repository.

**Round 2: text rules.** About 100 short samples:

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

- **Engine:** running it in the browser gives every tester a copy. Parts of the
  engine data derive from IBM and ETI material that the project cannot license
  ([NOTICE](../vendor/openevv61/NOTICE),
  [#81](https://github.com/hozosch/Reloq-C/issues/81)). The project already
  distributes this publicly, so the owner of this site accepts it and tells
  testers where the data comes from. The page shows that notice.
- **Source:** GPL-3.0 requires offering the matching source to testers.
  `web/make-round.mjs` puts the changes and build steps in every round, and the
  site links them.
- **Contributions:** testers agree to publish suggestions under CC0, like the
  [community dictionaries](../data/community/LICENSE.md), and not to copy from
  dictionaries or other protected sources.
- **Dutch exception words:** the Dutch module session wrote many of these by hand
  with Wiktionary's pronunciation in view; no list was generated from it. The
  owner keeps the list and credits Wiktionary (CC BY-SA 4.0) in the module.
- **Seed data:** [WikiPron](https://github.com/CUNY-CL/wikipron) has Dutch
  pronunciations from Wiktionary, whose data has separate licence terms. Check
  these before using it for anything that ships.
- **Personal data:** store an email address, region and native-speaker answer,
  and nothing else about the person. Deleting an account removes these and
  leaves anonymous feedback. Do not log submitted text with IP addresses.

## Build order

1. **Done as prototypes:** tester page, replay, proposal step.
2. **First version done** by the Dutch module session: text rules for typed
   sentences.
3. **First version done:** login by invitation, blind comparisons, own sentences,
   an owner page and an export for the job.
4. **First version done:** the hourly job and draft rounds.
5. **Suggestions:** respelling, phonemes and rules.
6. **Code job:** only after several rounds of settings have worked well.

Try the site with two or three testers before building the rest.

## Deployment

One Docker image that runs on a home server or on Fly.io. Start from the
Dockerfile that `mix phx.gen.release --docker` creates. It uses Debian and runs
as an unprivileged user.

- **Site image:** the web app only, without an engine. A new round does not need
  a new image.
- **`/data` volume:** `feedback.db` and `rounds/`.
- **Job image:** Node, Claude Code and the tuning scripts, on the home server.
  It fetches from and posts to the site with a token and accepts no incoming
  connections.
- **Engine modules:** built with Emscripten on a development machine, then
  uploaded as part of a round.
- **Migrations:** run when the container starts, because the volume is not
  available while the image is built.
- **Settings:** host name, secret key and SMTP details as environment
  variables. Magic-link login needs working outgoing email.
- **HTTPS:** a reverse proxy on the home server; Fly.io's proxy there.
- **One instance only.** SQLite uses a local file, so do not scale
  to several containers.
- **Backup:** a daily copy made with SQLite's backup command, stored elsewhere.
  Copying the live database file can produce a damaged backup.

The home server is the simpler start for an invited group. Moving to Fly.io
later means copying `/data`, adding a `[mounts]` entry to `fly.toml` and
changing the settings.

Keep the web app in its own repository, because its dependencies and releases
are separate from the engine. The files in `web/` that talk to the engine belong
in this repository.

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

Made on 24 December 2026:

4. The engine runs in the browser as WebAssembly.
5. Testers submit and annotate their own sentences.
6. A `claude -p` job turns feedback into proposals for the next round.
7. Testers get a notice about the data source.
8. The tuning job uses a Claude subscription.
9. Safari, phones and other limited browsers are out of scope for now.
10. German stays the base for now.
11. The Dutch *w* uses the engine's own w; *v* and *wr-* keep v.
12. The Dutch exception words stay, with a credit to Wiktionary.
13. The site will run on a home server.
14. The job runs every hour, and the owner opens each round.
