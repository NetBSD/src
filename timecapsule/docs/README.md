# Documentation

Three layers, each answering one question:

| Layer | Question | Content |
|---|---|---|
| Commit message | Why does this change exist? | Problem, approach, how it was tested |
| `features/<name>.md` | What must an implementation do? | One specification per feature, updated in the same commit as the code |
| `history/` | How did we find this out? | Dated logs, measurements, dead ends |

**Goal:** an implementor can write their own implementation of each feature from its page alone,
without seeing our code. Our code is one example of meeting the specification. The Wi-Fi pages
are the exception: they cover only the NetBSD glue and our patches to the open core.

## Writing a feature page

Copy `features/TEMPLATE.md`. Four rules:

- **State it, don't point to it.** Give constants, sequences and data layouts in the page. A source
  file name is a citation, never the definition.
- **Separate requirements from choices.** Say what the hardware demands and what this
  implementation merely does.
- **Keep NetBSD detail in the last section.** The rest should serve someone writing for another system.
- **Mark unknowns.** If a value works but its meaning is unknown, give the value and say so.

## Sources

Use information that is public and usable under a BSD licence, preferring, in order: measurements
on our own hardware (logged in `history/`), public vendor documents (including data sheets
published by distributors such as Mouser or DigiKey), BSD- or MIT-licensed code, and public
specifications. Flag GPL code, Apple material and confidential documents; look for a replacement
before relying on them, and never copy code from Linux except the Wi-Fi open core.
