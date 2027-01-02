Bedre @VERSION@ for Linux
A drum plugin with 12 kits you can mix, and grooves you drag into your music app.

You need: 64-bit Linux on an Intel or AMD computer, from about 2022 or later (glibc 2.35, such as Ubuntu 22.04, Debian 12 or
Fedora 36), and a music app that loads VST3 instruments, such as REAPER, Bitwig Studio or Ardour.

To install
1. Close your music app.
2. Open a terminal in this folder and run:  ./install.sh
   It puts Bedre in ~/.vst3 and removes older copies of Bedre. Your settings, sounds and saved kits stay.
   Or copy the Bedre.vst3 folder into ~/.vst3 yourself.
3. Open your music app and find Bedre among the VST3 instruments. If it is missing, rescan plug-ins.

To remove it:  ./install.sh remove

Licences
Bedre's code is under the GNU AGPL v3 (LICENSE.txt). The source is at https://github.com/graavis/bedre
The sounds, grooves and typeface keep their own terms, listed in CREDITS.txt.
VST is a registered trademark of Steinberg Media Technologies GmbH.
