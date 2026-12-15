# Writing modes

[Project home](../README.md) · [Saved sentences](#saved-sentences) · [Custom modes](#custom-modes) · [Troubleshooting](../README.md#troubleshooting)

Choose **Normal** for missing-letter corrections and shorthand. Choose a writing style when you want AKA to rephrase the whole message.

- **Mac and Windows** — Open **Preview a Rewrite** to try a style privately. Choose **Writing Mode** from the menu to switch styles. Selecting the active style again returns to Normal.
- **Android** — Preview a style in the app and tap **Use on keyboard**, or tap the mode name above the letter keys. Turn off **Send after rewriting** to review every draft before sending.

## Style comparison

These two prompts have fixed [built-in replies](../examples.h). Try them in Preview to compare styles. Then change a detail or add a second sentence to test an original message. Generated wording can vary.

| Mode | `hi how are u` | `Can you send me the file?` |
| --- | --- | --- |
| **Ancient English** | Hail, friend! How farest thou? | Wilt thou dispatch the file unto me? |
| **Formal English** | Greetings. How have you been? | Could you provide me with the file? |
| **Polite English** | Hello! May I ask how you are doing? | Would you mind sending me the file, please? |
| **Shakespearean English** | Good morrow, dear companion! How fares thy spirit? | Prithee, wilt thou convey the file to me? |
| **Casual / Gen Z** | yoo wsp how u been? | yo can u drop me that file? |
| **Concise English** | Hey, all good? | File, please? |
| **Pirate English** | Ahoy, matey! How be ye? | Could ye steer that file my way, matey? |
| **Business** | Hello, how is everything going? | Could you share the file with me? |
| **Diplomatic** | Greetings, I trust you are well? | Might it be possible to forward the file to me? |
| **Academic** | Greetings. How would you describe your current well-being? | Could you make the file available to me? |
| **Direct** | Hey, how's it going? | Will you send the file over to me? |
| **Plain English** | Hello, how are things? | Can I get the file from you? |
| **Warm and Friendly** | Hey there, how have things been with you? | Could you send that file my way, please? |
| **Laid-back** | hey, how's life treating you? | hey, mind passing me that file? |
| **Enthusiastic** | Hey there! How's life going?! | Hey! Could you send that file my way? |
| **Text Message** | hey hru? | can u send me the file pls? |
| **Victorian English** | Good day to you. How have you been keeping? | Would you be so kind as to forward the file to me? |
| **Royal Court** | Greetings, esteemed companion. How fare thee this day? | Wouldst thou honour me by sending the file? |
| **Medieval Knight** | Well met, noble friend! How dost thou fare? | Wilt thou entrust the file to me, good friend? |
| **Fantasy Mage** | Well met, traveler. How fares your spirit? | Canst thou summon the file to my side? |
| **Poetic** | Hello, how beats your heart today? | Might the file find its way from you to me? |
| **Film Noir** | Hey, how's the world treating you? | Can you slide that file my way? |
| **Robot** | Greetings. What is your current status? | Can you initiate file transfer to me? |
| **Starship Crew** | Greetings, crew member. What's your status? | Can you transmit the file to my station? |
| **Newsroom** | Hello. How are you faring today? | Can you forward the file to me? |
| **Coach** | Hey, champ! How are you feeling? | Can you pass that file my way, champ? |
| **Gentle** | Hi there, how have you been feeling? | Could you please share that file with me? |
| **Detective** | Hello there. How have things been on your end? | Could you hand the file over to me? |

## Saved sentences

Use a saved pair when you need the same wording every time. A match can cover the entire message or one sentence in a longer draft. Your saved pair takes priority over the built-in reply and AI generation for that style.

**Android** — Choose the preview style, tap **Saved sentences for this style**, and enter the original sentence and its replacement. Tap an existing pair to edit or delete it.

**Mac and Windows** — Open **Writing Mode → Edit Saved Sentences**. In `sentences.txt`, put the exact mode name in brackets above its rules. For example, save two different replies to `brb`.

```ini
[Formal English]
brb = I will return shortly.
Can we talk later? = Could we continue this conversation later?

[Shakespearean English]
brb = I shall return anon.
```

Save the file, choose **Reload Settings and Custom Words**, then select the mode again. To delete a rule, remove its line and reload.

- Matching ignores case and a final period. Include a question mark if you plan to type one.
- Use plain ASCII with different wording on each side. Keep `=` out of the original text.
- The original can contain up to 255 characters and the replacement up to 511. Desktop supports 128 pairs per file. Android supports 128 pairs per style.
- Saved pairs live in plain text on your device. Leave out private details.

## Custom modes

**Android** — Edit **My style** in the app. Tap **Save and preview my style**, then **Use on keyboard**.

**Mac and Windows** — Choose **Writing Mode → Edit Custom Modes**. Add a section like this to `modes.txt`.

```ini
[Club Chat]
base=Polite English
tone=clear, friendly English for a school club
see you later=See you at the next meeting!
```

Save and choose **Reload Settings and Custom Words**. Reloading returns to Normal, so select **Club Chat** to try it. Type `see you later` in Preview to check the exact replacement. Then try `can we meet on friday?` to hear the custom tone.

Desktop supports ten custom modes. Choose a built-in style as the base. An optional `tone` of up to 127 ASCII characters overrides its description. Exact whole-message replacements skip generation. Other phrase substitutions run before generation.

Mac settings live in `~/Library/Application Support/AKA`. Windows settings live alongside `AKA.exe`.

## When a draft is held

AKA checks each sentence before assembling the final message. If a sentence still fails after retries, the tracked message stays unsent. Preview can identify the sentence. Try simplifying it, defining a saved pair, or pausing AKA and sending the original manually. Always check names, numbers and meaning in important messages.
