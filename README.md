# Devil's Resonance

**Tekken 7 accessibility mod by buu420 · 0.4.5 Beta**

Devil's Resonance reads the menus, character selection, move list and subtitles through your screen reader. Listen for the opponent's position and distance, changes of side and the pitch of both health bars. The English narrator describes the opening, Story and character episodes.

**New in 0.4.5** — Pause Practice and choose **Simple Select** to change either fighter. Prism reads the active character, costume and side as you move. **Stage Select** now announces your confirmation and keeps up when you hold a direction.

## Install on Windows

You need **TEKKEN 7 on Steam, English, build 10546199** and the [x64 .NET 9 Desktop Runtime](https://dotnet.microsoft.com/en-us/download/dotnet/9.0) (9.0.8 or a newer 9.0 patch). The streamlined Reloaded-II loader and Prism are included. Close the game before installing, updating or removing the mod.

Choose one installation method.

- **Amethyst Accessibility Mod Manager** — Enable the buu420 source, refresh the catalog and include Beta releases. Find TEKKEN 7 and choose Devil's Resonance. The package checks the game build, runtime and existing files before installation. Use the manager to uninstall.
- **Windows ZIP** — [Download Devil's Resonance for Windows](https://github.com/buu420/devils-resonance/releases/download/v0.4.5/DevilsResonance-v0.4.5-beta-windows.zip). Extract the whole ZIP to a separate folder. Run `Install.cmd`. It looks for your Steam copy and asks for the folder containing `TEKKEN 7.exe` if necessary. Keep the extracted folder. Run its `Uninstall.cmd` to remove the files it installed.

**Updating from 0.4.4** — In Amethyst, refresh the buu420 catalog with Beta releases enabled and choose Update. For the standalone download, run the old folder's `Uninstall.cmd` first and then the new folder's `Install.cmd`. Your preferences stay in place.

If setup reports an existing loader, leave it in place until you know which mod owns it. Remove a previous installation using its own uninstaller before switching methods. Neither installer replaces the Steam executable or installs settings or saves.

Start your screen reader and launch Tekken 7 normally through Steam. F8 repeats speech. For the accessibility menu, open Options and press F4. Use F7 for controls and F9 to hear the health tones.

## Getting started

Listen for "Devil's Resonance." Use the normal game controls. On a default Xbox controller, use the D-pad to move, A to confirm and B to go back. The game can change its confirm and back assignments.

From the main menu, choose Offline, then Practice. Up from Arcade Battle wraps to Practice. Pick a side, confirm your character, choose the other fighter, then choose a stage. Press X at character select to browse costume slots. The reader says "Random" while the portraits or stage previews cycle.

On the matchup screen, F7 repeats supported Rage Art and Rage Drive commands. Press Menu or Start in Practice to pause. The first tab includes Move List and Sample Combos. In a command, forward means toward the opponent. Each command star is spoken as “star, neutral.” Release the direction so the stick or D-pad returns to center. A sample combo’s difficulty rating is read separately. "Plus" means press together. "Quickly" marks the sequence inside brackets. Press X in the move list to hear the symbol guide. Press F8 to hear a long move or combo again. The damage value for a sample combo comes from the visible list.

### Changing fighters and stages in Practice

Pause and choose **Simple Select** to keep the current stage. On Character, press left or right to cycle fighters, or press Confirm to open the scrolling list. Up and down move through the list. Confirm chooses a name and Back cancels the preview. On Customized Slots and Side, use left and right to change the value. **F8** repeats the current player, highlighted item and controls. **F7** repeats the controls.

Move to **Confirm** to hear your fighter, costume and side. Confirm to edit the CPU fighter. Back from the CPU panel returns to your choices. Confirm on the CPU panel applies both selections. Side changes take effect for the health and position cues when play resumes. Press **F11** to check your side and **F8** to read the visible damage panel.

To keep both fighters and change stages, choose **Stage Select** and answer Yes. The reader announces the highlighted stage and its displayed features. Random stays Random until the game reveals the matchup. Back from the grid asks whether to return to Character Select. Choose No to stay on the same stage tile.

## Listening at startup

When the splash image appears, the narrator describes it during the first loading screen. Then you’ll hear the publisher and technology logos, the opening movie and the title screen. Press **F6** to cycle through Narrator, Prism and Off. This is the same saved setting used in Story. You can also change it under Options, Accessibility, Scene descriptions.

Spoken subtitles take priority. Seven shots in the opening fall during dialogue. Press **F3** to hear the latest visual description through Prism, even during dialogue or with automatic descriptions off. Skipping a scene ends its narration. On the title screen, **F8** repeats “Tekken 7. Press any button.” Press a game button to continue.

[Read the startup descriptions in order](narration/scenes.md#startup) or [listen to the first opening description](narration/bank/OPENING_1170.wav).

## Offline modes

- **Story** reads difficulty stars, instructions, supported chapter titles, illustrated narration, subtitles, character episode text and battle prompts. Listen for the control guide at the bottom of the screen. Use F7 to repeat instructions and F8 to repeat the current text. Holding Assist briefly gives the game time to show the available moves.
- **Arcade Battle** announces the matchup, promotion chance, fight money and the Continue countdown. **Treasure Battle** also reads rank changes, rewards and end-of-match choices.
- **VS Battle** asks each player to press Menu on their own controller. The reader identifies who chooses the stage. F5 switches which fighter the tones follow.
- **Practice** offers F8 for the visible damage panel during play. The menu has separate controls for Punishment Training. Left and right switch between Begin Training and the move checklist.
- **Ultimate Tekken Bowl** reads the pin type, character ratings, current throw, button prompts, speed, supported scores and standing pin numbers. The curve tone moves left and right with the needle. The power tone climbs as the bar fills. The distance volume controls both meters. Selecting Off for distance silences them. In Striker, listen for frame, score and balls remaining.

## Reading the menus

Use **F7** for the controls on the current screen and **F8** to repeat the selection, dialog or page. With the default controller assignments, press X on the main menu to expand the current news article.

- **Player Information** opens on Offline Mode. Switch pages with the bumpers. Use **F1** for the previous statistic, **F2** for the next and **F8** for the whole page. Y opens the character rankings. Confirm a character to hear their details. X on that page changes character.
- **My Replays & Tips** reads the selected recording, including the fighters, stage, score, date and favorite status. During playback use F7 for the guide and the Menu button to open the replay settings.
- **Customization** reads fighter and slot, item name, equipped status and displayed costs. The color picker gives an approximate color name and the swatch row and column or gradient coordinates. Saved colors are identified by slot. Click the right stick on the equipment screen for Model Viewer. F7 reads its controls.
- **Gallery** reads collection progress, selected movies and artwork, including available prices and unlock requirements. F8 includes the current Fight Money balance when the game supplies it.
- **Options** includes control assignments, button tests and Accessibility. The button test announces newly pressed buttons. Press F7 for the exit controls.
- **Online** reads the entry prompts, match menu choices and leaderboards. Testing stopped before matchmaking or session entry. If Tekken asks to reset Online Mode data, review the choice carefully. The mod never confirms it for you.

## First launch and agreements

On first launch, choose your region and review the agreements and optional data sharing choices. You can revisit optional sharing in Options, Game Options, Data Analysis Settings.

For a long agreement, tap Down or Up to scroll one line at a time. The reader says what changed. Press F8 for the whole visible page. At the end, listen for the highlighted choice and use Left or Right to review the choices before confirming. The mod never accepts an agreement automatically.

If an NVIDIA Highlights prompt appears, it belongs to NVIDIA. The mod cannot read or dismiss that window.

## Accessibility settings

From the main menu open Options. Go up from Game Options or down from Credits to reach Accessibility, then confirm. F4 opens the same page from the Options list. Up and Down move through ten settings. The list scrolls and wraps. Left and Right change and save a value. Confirm previews the current sound. Back returns to the Options list.

Press F7 to repeat the instructions. Changing a distance sound previews it immediately. A volume of zero silences that channel.

- **Distance** starts on Wood click. The other choices are Muted knock, Mellow tone, Classic beep and Off.
- **Distance volume** starts at 90 percent.
- **Health tones** start on. The heartbeat is your fighter. A higher, short ping is the opponent. Higher pitch means more life. Both use the original Budokai sound banks. Health is never spoken. F9 plays both sounds even if automatic health tones are off.
- **Health volume** starts at 100 percent of the Budokai playback level.
- **Side changes** starts on. Left and right describe your fighter’s side. Distance sounds come from the opponent’s side and quicken at close range.
- **Player** starts on Player 1. In Practice the heartbeat follows the side you confirm before character select. Setting Player to 2 tracks the other fighter instead. F5 toggles and saves this setting. A throw that switches sides keeps the heartbeat on the same fighter.
- **Menu speech** starts on. Dialogs, manual repeat and the accessibility settings remain available when automatic menu speech is off.
- **Subtitles** starts on and reads supported visible game text. This works independently of scene descriptions.
- **Scene descriptions** starts on Narrator. Pick Prism to hear descriptions in your screen reader voice, or Off to disable automatic descriptions. Use F6 to cycle these three choices.
- **Fighter panning** starts at 100 percent. From Distance, press Up once to reach it. Left and Right change strength in steps of 10. Off restores the game's normal mix. Confirm previews two clicks or tones, first left and then right, using the distance sound and volume. With panning Off, both play in the center. With Distance set to Off, the preview uses Wood click. A distance volume of zero silences the preview.

During a fight, listen for the fighters' own swings, impacts, grunts and footsteps. These move farther apart in stereo as the fighters back away. When they switch sides, the sounds follow them. The effect is independent of the distance cue, health tones, player setting and side announcements. Unidentified sounds keep their original mix.

## Listening to Story

Under Story, use the shoulder buttons to switch between the main story and character episodes. Use the D-pad to choose a picture. The reader gives its name and any New or Cleared status. Confirm to start. For a timed button prompt, respond to the first word you hear. F7 repeats the current instructions, including gun and Assist controls.

The prerecorded English narration uses a locally generated version of Brice’s voice for startup, Story and character episodes. He describes visual action when there is space between lines. The game clock controls playback. Pausing, skipping or leaving a movie stops recorded descriptions. Captions and menus have priority. When dialogue fills a scene, press **F3** to hear the most recent description through Prism. You can pause the movie first to make time to listen. F3 never reads ahead. Press F8 for the current subtitle or menu choice. Some movies, transitions and combat animations have little or no space for narration.

In the Special Chapter, release Assist during the opponent’s windup so the game can show the short Rage Art control. On the default Xbox layout, press the right bumper when the prompt appears. If you changed your controls, use the button you assigned to Rage Art.

In a character episode, press Confirm after reading each opening page. When loading finishes, wait for “Menu button. Begin battle” and press Menu or Start. A character’s ending plays after you win. You can use the same F3 and F6 controls as in the main story. In Jack-7’s ending, listen for “Letter.” Press Menu or Start to pause, then F8 to hear the appointment. The signature is included once the camera shows it. The [letter is also in the transcript](narration/scenes.md#jack-7).

[Read the scene descriptions by chapter or character](narration/scenes.md). This contains spoilers. Each scene starts its own clock. You can also [listen to a sample of the recorded narrator](narration/bank/CH01_01_1300.wav).

## Keyboard shortcuts

| Key | Action |
| --- | --- |
| F1 / F2 | Review the previous or next statistic in Player Information, Character Information or leaderboard details |
| F3 | Speak the latest scene description, including while a movie is paused |
| F4 | Open or close Accessibility when the Options list has focus |
| F5 | Switch the tracked player |
| F6 | Cycle scene descriptions between Narrator, Prism and Off |
| F7 | Read the current button guide |
| F8 | Repeat the visible dialog, subtitle, focused item, statistics page or Practice damage panel |
| F9 | Play both health sounds on demand |
| F10 | Cycle and preview the distance sound, including Off |
| F11 | Repeat the tracked fighter's side |

## Try the sounds outside the game

[Listen to the four distance sounds](audio/demos/distance.wav). Wood click starts at 0.3 seconds, Muted knock at 8.5, Mellow tone at 16.7 and Classic beep at 24.9. Each sound starts in the center and then approaches from one side.

[Listen to the Budokai health sounds](audio/demos/health.wav). Each pair plays your heartbeat first and the opponent ping second. The preview steps from full to empty in 20 percent intervals. Gameplay has 11 pitch levels, including zero. The mod samples both life bars together and limits repeated automatic notes during rapid hits.

## Scope and testing

In 0.4.5, we tested both Simple Select panels in Practice, including scrolling, confirming and canceling. After changing sides, F11 and F8 matched the fighter's position and the visible damage panel. Prism read all 29 stage names and Random. We also checked the stage confirmation, both return prompts and the first fight on the new stage.

In 0.4.4, simulated controllers on a private desktop were used to test both starting sides, side switches, identical moves from two Kazuyas and the Off, 50 percent and 100 percent settings in Practice. Windows audio measurements confirmed that swings favored the expected speaker. Please report any sounds that come from the wrong side with the fighter, move, stage and speaker or headphone setup.

Checks across versions cover startup, first-run setup, Story, character episodes, Arcade, Treasure, local VS, Practice, Ultimate Tekken Bowl, the main menu branches and selected Online screens. These were private tests on the English Steam installation with simulated controllers. Prism rendered speech into memory for these tests. Physical controller feel and listening to normal NVDA output over the game still need confirmation.

The recorded descriptions are in English. Color names are approximate. Staff credits, image-only content and unusual unlock dialogs may have gaps. Online play, lobbies and the Store are untested.

## Files and troubleshooting

If the greeting is silent, confirm the game build and the 64-bit .NET 9 Desktop Runtime. Start your screen reader before the game. For help, [open an issue](https://github.com/buu420/devils-resonance/issues) and include the game build, mod version, screen reader, screen name and steps to reproduce the problem. Leave your save files and account details out.

The startup DLL is `TekkenGame\Binaries\Win64\dinput8.dll`. The loader log is `Tekken7Access\Reloaded-II\Tekken7Reloaded.log`. Look in `Tekken7Access\Reloaded-II\Mods\Tekken7.Access` for the mod log `access.log` and your saved preferences in `settings.ini`. The mod keeps these folder names for compatibility. To disable the mod temporarily, close the game and rename its startup DLL to `dinput8.devils-resonance-disabled`. Restore its original name before updating or uninstalling.

[Build the mod](BUILD.md) · [Third-party software](THIRD_PARTY_NOTICES.md) · [Release notes and checksums](https://github.com/buu420/devils-resonance/releases/tag/v0.4.5)

Devil's Resonance is an independent community project for players who own Tekken 7.
