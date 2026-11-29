BeniOS Lite is a desktop os for the ESP32 S3 and it is still under development. It was made by Claude.

How to use:
1st: upload the code on the ESP32 S3 via Arduino IDE
2nd: Cunnect to the board's network (BeniPC)
3rd: open http://192.168.4.1 in a browser
4th: you can see the desktop and the wifi settings.

Apps:
Wifi: shows nearby networks the board can connect to. If you click on one and write the password (if it has one), and click connect, the esp will be connected to the internet.
Browser: Not the best browser, but it can show text-only sites.
Files: if you connect an SD card (the pins are labeled in the files app), you can view the files on the card (not tested)
Store: Store is kind of buggy for now, so please don't use it
System: shows information about the device
AI: It talks to the Anthropic Claude API over the internet. You need your own API key from console.anthropic.com, and each answer uses a little API credit. (not tested)
B-mail: is a simple email software (not tested)
Video player: you paste a direct video file link (.mp4, .webm or .mp3) and press Play. The video opens full screen in your laptop's browser page. The ESP32 downloads it and passes it to your laptop. Your browser does the decoding, so you get full colour and sound.YouTube, Netflix and other site pages can't play. Only direct file links work. The ESP32's radio is shared, so expect roughly 1–2 Mbit/s. Low-resolution files (about 360p) work best, and buffering is normal. The desktop freezes while the video plays and comes back when you press Close video. There's a "Sample" button using a w3schools demo clip. (not tested)
More apps are added soon!
Note: reformat the sd card as FAT32. after you plug it in, the esp will automatically write the following structure:
/                    (card root)
├── apps/            .bapp apps; the Store installs here
│   ├── hello.bapp   example app, created automatically
│   └── note.txt     created by the Notes app
├── downloads/       files saved from the Browser or the Store
└── wallpapers/      pictures added with the "Picture" button

Update: added a v2.2 with the background changeable (still not tested)
Update2: added a v2.3 with google api keys at ai and a working appstore: Make your own app

1.Copy counter.bapp to the SD card's /apps folder, or write a new text file ending in .bapp.
2.Edit it with the commands from BAPP_REFERENCE.txt.
3.Click it in Files to run it.
(some app examples are providied. Also, see BAAP_REFERENCE.txt)

If you have any questions/bugs, please write them.
