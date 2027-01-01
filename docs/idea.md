# The idea

An Eee PC 701 is too slow for today's desktops and websites, but it is small, sturdy, has a real keyboard, and is just the right size for a child. The question behind this project is: what would its software look like if it were made for one child, on that one machine?

## What it should be

- **Simple.** The child turns it on and picks a planet. There is no desktop to keep in order and no way to break the system.
- **Creative first.** Drawing, building houses and making music matter as much as exercises.
- **Room to grow.** Easy levels first, hard ones for later, and nothing locked. Texts are simple, but never babyish.
- **Mistakes are useful.** A question that went wrong comes back later, a few at a time. There are no rankings, and skipping a day costs nothing.
- **A way to real computers.** Files, folders, copy and paste and the usual shortcuts work as they do elsewhere, so what the child learns here is useful later.
- **Good-looking.** Old hardware doesn't have to look old. All apps share one look, called *Spazio* ("space").
- **Honest about the hardware.** If something is slow on a 900 MHz processor, it is redesigned, not just accepted.
- **Easy to look after.** Parents need no technical knowledge, and whoever maintains it can live in another town.

## Choices, and why

**Debian 12, 32-bit, installed minimal.** The processor can't run 64-bit systems. Debian 12 still supports it, and a minimal installation leaves nearly all of the memory free.

**A launcher instead of a desktop.** Earlier attempts put a kiosk mode on top of a normal desktop. They were heavier and there was always a way to get lost. Now the launcher *is* the interface.

**Apps from scratch.** Well-known programs such as 3D house designers were too heavy for this machine, or didn't fit in 800×480. A small app that does fewer things, quickly, is more fun than a big one that stutters. *Architetto* is the example: a plan on a grid and a model seen from a fixed angle give the pleasure of designing a house without real-time 3D.

**C and SDL2, drawn by the processor.** The old graphics chip was slower through software OpenGL than plain memory copies are. Apps draw in memory and only touch the parts that change.

**Pictures made in advance.** Icons and backgrounds are drawn as SVG on a modern computer and saved as PNG, so the Eee PC only has to copy them.

**A phone as the parents' screen.** Parents already have one, it has a good screen, and nothing needs to be installed on it.

**First the virtual machine, then the real one.** The VM has the same screen size, memory and disk size, and its processor is slowed down to about the speed measured on the real Eee PC.

## Planets

| Planet | Apps |
|---|---|
| Creare (create) | Disegno, Fumetti, Cartoni animati, Mattoncini, Architetto |
| Matematica (maths) | Meteoriti, Tabelline, Geometria, Robot, Pizzeria, Mercato |
| Scienze (science) | Sistema solare, Corpo umano, Animali, Circuiti |
| Geografia (geography) | Italia, Mondo, Bandiere |
| Musica (music) | Tastiera, Canzoni, Ritmi |
| Giochi (games) | Scacchi, Sudoku, Memoria, Labirinto, Parole |
| Computer | Il computer, Scrivi |
| Storie (stories) | Letture, Crea una storia, Il mio diario |

The list lives in [`vm/system/base/apps.conf`](../vm/system/base/apps.conf). An app without a command shows "in arrivo" ("coming soon").
