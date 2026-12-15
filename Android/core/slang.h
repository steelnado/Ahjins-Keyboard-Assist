// These exact tokens take priority over guesses from the frequency dictionary.
static const char protected_words[] =
    "abt acc af afaik afk aight ain't aint alr asap ate ateee atm aura ayo ayoo b4 baddie "
    "baddies bae based bbg bbl bc bcs bcz bday bestie besties bet bf bff bffr bffs bfr bigback "
    "blud boi bop brah brainrot brainrotted brb bro brodie broo brooo bros brudda bruh bruhh "
    "bruv bs bsf bsfs btw bussin bussin' bussing cap cappin capping chat chats chill chillin "
    "clapback clip clout clutch cmon cook cooked cookin cooking core cos coz crashout crazy "
    "cringe cringey cu cuz cya dawg deadass def delulu dgaf discord dm dms dnd dope drip drippy "
    "dub dubs duh dunno dw em extra ez ezpz facts fam fanum fav favs fax ffs finna fire fit "
    "fits flex flexing flop flopped fml fomo fps fr frfr frfrfr frick frl frr frrr frvr fs ft "
    "ftw fwiw fyi fyp g2g gang gc gcs gcse gf gg ggez gggg ggs ggwp gimme gl glaze glazing glhf "
    "gm gn gng goat goated gonna goofy gotta gr8 grind grwm gtg gurl gyat gyatt ha haha hahaha "
    "hbd hbu hehe highk highkey highkeyyy hml hmu hn homie homies hru hype hyped ian ic icl "
    "iconic icymi id idc idcc idccc idek idfk idgaf idgi idk idkk idkkk idky idrc idrk idts idw "
    "ig ight iirc ikr iktr ikyk ily ily2 ilysm ilyt ima imho imma imo imy imysm insane insta "
    "ion irl istg iyk iykwim iykyk jk jkjk js jus k kinda kk kms l l8 l8r legit lel lemme lesgo "
    "letsgo lfg lil lit lmao lmaoo lmaooo lmfao lmfaoo lmk lockedin lokey lol loll lolll lolol "
    "lols lolz lowk lowkey lowkeyyy lowks ltr luv lwk mad mb mbn meh mew mewing mfw mid mk mog "
    "mogged mogging mood moot moots msg na nah nahh nahhh nbd nd ngl nm nocap noice noob noobs "
    "np npc npcs nt nty nuh nvm nvr nws nyc obby obv ofc ohio ok okay okie okk okkk okok omfg "
    "omg oml omw ong ongg oof oomf oomfs ootd op opp opps otp otw peak periodt pfp pls plss "
    "plsss plz pm pmo pog poggers pookie pov ppl probs prolly pve pvp r ragebait ratio ratioed "
    "rbx real rip rizz rizzed rizzing rizzler rizzy rlly rly rn roblox robux rofl rp salty "
    "savage serve serving shawties shawty sheeesh sheesh sheeshh ship shook sick sigma sigmas "
    "simp simping sis skibidi slaps slay slayed slaying slays sm smd smh smol smt smth smthn "
    "snatched solulu sorryy sorta spam spotify srs srsly sry stan stfu stg sth sup sus sussy "
    "sybau tax tbf tbh tbhh tbr tdy tf tfw tgif tho thoo thx tiktok tks tl tldr tmi tmr tmrw "
    "touchgrass tryna ts ttyl ttys ttyt tuff tweakin tweaking twin twt txt ty tysm tyt tyty "
    "tyvm u uh unalive unc unhinged ur valid vibe vibes vibin vibing vro wanna wat wb wbu wdym "
    "wdyt wfh whatsapp wht wild wip womp wp wru wsg wsp wtevr wtf wth wtv wya wyd wydm wydrn "
    "wym x xd xdd xo xoxo xx y y'all ya yah yall yap yapfest yapper yappin yapping yaps yday ye "
    "yeah yeet yep yh yikes yk ykw ymmv yo yolo yoo yooo yt yuh yup yw ";

// Only used for missing=edc. The shortcut ix keeps the pronoun i untouched.
static const struct {const char *typed, *term;} aliases[] = {
    {"ap", "cap"},
    {"appin", "cappin"},
    {"apping", "capping"},
    {"bai", "baddie"},
    {"bais", "baddies"},
    {"bas", "based"},
    {"bigbak", "bigback"},
    {"brainrott", "brainrotted"},
    {"bsti", "bestie"},
    {"bstis", "besties"},
    {"bt", "bet"},
    {"flx", "flex"},
    {"gaf", "dgaf"},
    {"ggz", "ggez"},
    {"glaz", "glaze"},
    {"highky", "highkey"},
    {"highkyyy", "highkeyyy"},
    {"homi", "homie"},
    {"homis", "homies"},
    {"ifk", "idfk"},
    {"igaf", "idgaf"},
    {"igi", "idgi"},
    {"iir", "iirc"},
    {"ik", "idk"},
    {"ikk", "idkk"},
    {"ikkk", "idkkk"},
    {"iky", "idky"},
    {"irk", "idrk"},
    {"isor", "discord"},
    {"iw", "idw"},
    {"ix", "idc"},
    {"ixx", "idcc"},
    {"ixxx", "idccc"},
    {"iymi", "icymi"},
    {"lmm", "lemme"},
    {"lokin", "lockedin"},
    {"loky", "lokey"},
    {"lowky", "lowkey"},
    {"lowkyyy", "lowkeyyy"},
    {"mogg", "mogged"},
    {"mwing", "mewing"},
    {"noap", "nocap"},
    {"ook", "cook"},
    {"ookin", "cookin"},
    {"ooking", "cooking"},
    {"ookt", "cooked"},
    {"pooki", "pookie"},
    {"priot", "periodt"},
    {"ragbait", "ragebait"},
    {"rashout", "crashout"},
    {"ringy", "cringey"},
    {"rizzlr", "rizzler"},
    {"shawtis", "shawties"},
    {"shsh", "sheesh"},
    {"shshh", "sheeshh"},
    {"skibii", "skibidi"},
    {"tlr", "tldr"},
    {"touhgrass", "touchgrass"},
    {"twakin", "tweakin"},
    {"uz", "cuz"},
    {"vib", "vibe"},
    {"vibs", "vibes"},
    {"wy", "wyd"},
    {"wyrn", "wydrn"},
    {"wyt", "wdyt"},
    {"yapfst", "yapfest"},
    {"yappr", "yapper"},
    {"yiks", "yikes"},
};
