# 3DCC to CA skin converter

## You

That is lovely!!  Everything works perfectly, and all of my skins and images are now available, I can just copy the ones I want to the Skins folder and commit them... I actually wonder if I should add a separate folder with optional skins/images, committed to repo and maybe offered as a separate download, with instructions on how to include the ones you want in the installed folder??

## Claude

I think it's a good idea. A few thoughts:

- **A folder in the repo is enough to start.** Something like `Skins-extra`, holding the `.skn` and `.png` pairs, plus a short README with a contact sheet of the pictures. People can see the previews right on GitHub and download only the pairs they want. A separate download adds a step to every release; if you want one later, your Makefile could zip the folder and attach it to the release.
- **Instructions:** copy both files of a pair into CA's Skins folder, then pick the skin in Options > Display. One thing to check: for an installed copy under Program Files, writing to that folder needs admin rights. If CA can also read skins from the settings folder, that's the friendlier place to tell people to use.
- **Licensing:** I'm not a lawyer, so treat this as a flag, not advice. Some schemes came from other people: JaSMiN's own libraries (Jote, Win3000, the Tutorial set) and possibly others you downloaded back then. A list of color numbers probably isn't protected, but the names and the collection might be, and you release your own work under CC0. A line in `THIRD-PARTY-NOTICES.txt` naming where each set came from would cover it, or you could ship only schemes you know are yours or clearly free.

