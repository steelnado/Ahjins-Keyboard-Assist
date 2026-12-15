package app.ahjin.aks;
import java.util.Locale;
final class Words {
    static final String[] modes = { "Normal",
        "Ancient English",
        "Formal English",
        "Polite English",
        "Shakespearean English",
        "Casual / Gen Z",
        "Concise English",
        "Pirate English",
        "Business",
        "Diplomatic",
        "Academic",
        "Direct",
        "Plain English",
        "Warm and Friendly",
        "Laid-back",
        "Enthusiastic",
        "Text Message",
        "Victorian English",
        "Royal Court",
        "Medieval Knight",
        "Fantasy Mage",
        "Poetic",
        "Film Noir",
        "Robot",
        "Starship Crew",
        "Newsroom",
        "Coach",
        "Gentle",
        "Detective",
        "My style" };
    static String fix(String word) {
        String result;
        switch (word.toLowerCase(Locale.US)) {
            case "ap": result="cap"; break;
            case "appin": result="cappin"; break;
            case "apping": result="capping"; break;
            case "bai": result="baddie"; break;
            case "bais": result="baddies"; break;
            case "bas": result="based"; break;
            case "bigbak": result="bigback"; break;
            case "brainrott": result="brainrotted"; break;
            case "bsti": result="bestie"; break;
            case "bstis": result="besties"; break;
            case "bt": result="bet"; break;
            case "flx": result="flex"; break;
            case "gaf": result="dgaf"; break;
            case "ggz": result="ggez"; break;
            case "glaz": result="glaze"; break;
            case "highky": result="highkey"; break;
            case "highkyyy": result="highkeyyy"; break;
            case "homi": result="homie"; break;
            case "homis": result="homies"; break;
            case "ifk": result="idfk"; break;
            case "igaf": result="idgaf"; break;
            case "igi": result="idgi"; break;
            case "iir": result="iirc"; break;
            case "ik": result="idk"; break;
            case "ikk": result="idkk"; break;
            case "ikkk": result="idkkk"; break;
            case "iky": result="idky"; break;
            case "irk": result="idrk"; break;
            case "isor": result="discord"; break;
            case "iw": result="idw"; break;
            case "ix": result="idc"; break;
            case "ixx": result="idcc"; break;
            case "ixxx": result="idccc"; break;
            case "iymi": result="icymi"; break;
            case "lmm": result="lemme"; break;
            case "lokin": result="lockedin"; break;
            case "loky": result="lokey"; break;
            case "lowky": result="lowkey"; break;
            case "lowkyyy": result="lowkeyyy"; break;
            case "mogg": result="mogged"; break;
            case "mwing": result="mewing"; break;
            case "noap": result="nocap"; break;
            case "ook": result="cook"; break;
            case "ookin": result="cookin"; break;
            case "ooking": result="cooking"; break;
            case "ookt": result="cooked"; break;
            case "pooki": result="pookie"; break;
            case "priot": result="periodt"; break;
            case "ragbait": result="ragebait"; break;
            case "rashout": result="crashout"; break;
            case "ringy": result="cringey"; break;
            case "rizzlr": result="rizzler"; break;
            case "shawtis": result="shawties"; break;
            case "shsh": result="sheesh"; break;
            case "shshh": result="sheeshh"; break;
            case "skibii": result="skibidi"; break;
            case "tlr": result="tldr"; break;
            case "touhgrass": result="touchgrass"; break;
            case "twakin": result="tweakin"; break;
            case "uz": result="cuz"; break;
            case "vib": result="vibe"; break;
            case "vibs": result="vibes"; break;
            case "wy": result="wyd"; break;
            case "wyrn": result="wydrn"; break;
            case "wyt": result="wdyt"; break;
            case "yapfst": result="yapfest"; break;
            case "yappr": result="yapper"; break;
            case "yiks": result="yikes"; break;
            default: return word;
        }
        if (word.equals(word.toUpperCase(Locale.US))) return result.toUpperCase(Locale.US);
        if (Character.isUpperCase(word.charAt(0))) return Character.toUpperCase(result.charAt(0))+result.substring(1);
        return result;
    }
}
