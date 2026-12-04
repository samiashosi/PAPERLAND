#include "chapters/chapter3/castle_dialogue.h"
#include "chapters/chapter3/castle_characters.h"

using namespace castle_chara;

namespace castle_dlg
{
#define F C_FLICK
#define P C_PIP
#define K C_TOCK
#define D C_DRAGON
#define Q C_PORTRAIT

static const Line EXT[] = {
    { P, "That's the biggest castle I've ever seen!", 0, 0 },
    { F, "And probably the most beautiful!", 0, 0 },
    { K, "Something is strange about its structure.", 0, 0 },
    { P, "What do you mean?", 0, 0 },
    { K, "That tower wasn't there a moment ago.", 0, 0 },
    { P, "THE CASTLE JUST MOVED!", EV_TOWER_MOVE, 0 },
    { F, "Maybe it's supposed to do that?", 0, 0 },
    { K, "Buildings do not normally rearrange themselves, Flick.", 0, 0 },
    { D, "You should not have come here.", EV_DRAGON_TOWER, 0 },
    { F, "Who are you?", 0, 0 },
    { D, "Someone who remembers what this castle has forgotten.", 0, EV_DRAGON_VANISH },
    { P, "Well... that was friendly.", 0, 0 } };

static const Line HALL1[] = {
    { P, "Finally! A normal room!", 0, 0 },
    { P, "I TAKE THAT BACK!", EV_CHAIR_MOVE, 0 },
    { K, "Interesting. The furniture seems to be reacting to our presence.", 0, 0 },
    { F, "Or perhaps it doesn't like visitors.", 0, 0 },
    { Q, "Visitors? We haven't had visitors in a hundred years!", EV_PORTRAIT_WAKE, 0 },
    { P, "Then you must be very lonely.", 0, 0 },
    { Q, "Lonely? I have been talking to myself for ninety-seven years!", 0, 0 } };

static const Line HALL2[] = {
    { Q, "Since you are here, answer me this. I wake when the sun appears. I close when darkness comes. What am I?", 0, 0 },
    { K, "A riddle! Let us study the three paintings carefully.", 0, 0 },
    { F, "A bird, the moon, a flower. Easy. Probably.", 0, 0 } };

static const Line HALL3[] = {
    { K, "Fascinating. A hidden compartment behind the painting.", 0, 0 },
    { P, "It's a piece of paper! It's glowing!", 0, 0 },
    { F, "A fragment of a story! There must be more of them.", 0, 0 },
    { K, "And a door has appeared on the right. Let us follow it.", 0, 0 } };

static const Line LIB1[] = {
    { F, "This library is incredible!", 0, 0 },
    { P, "Look! The books are flying!", 0, 0 },
    { F, "HEY!", EV_BOOK_HIT, 0 },
    { K, "Perhaps it wants you to read it.", 0, 0 },
    { F, "It could have asked politely!", 0, 0 },
    { D, "You are searching for something that cannot be found by looking.", EV_DRAGON_SHELF, 0 },
    { K, "Then how do we find it?", 0, 0 },
    { D, "Remember what has been forgotten.", 0, EV_DRAGON_VANISH },
    { P, "It really likes dramatic exits.", 0, 0 } };

static const Line LIBM[] = {
    { P, "Look! The dragon is standing beside the castle!", EV_MEMORY_BEGIN, 0 },
    { K, "It appears to be protecting something, not attacking it.", 0, 0 },
    { F, "Then why does everyone think it is a villain?", 0, EV_MEMORY_END },
    { K, "A very good question. And a second piece of the story.", 0, 0 } };

static const Line TOW1[] = {
    { P, "Why is everything upside down?", 0, 0 },
    { F, "Maybe we're standing the wrong way!", 0, 0 },
    { K, "That is not how gravity works!", EV_FLOAT_UP, 0 },
    { P, "I WOULD LIKE TO GO BACK DOWN NOW!", 0, 0 },
    { F, "I think I'm enjoying this!", 0, 0 },
    { K, "Stop moving! You're making the calculations difficult!", 0, EV_GRAVITY_NORMAL } };

static const Line TOW2[] = {
    { K, "This is not an ordinary missing page.", EV_FRAGMENTS_COMBINE, 0 },
    { F, "What do you mean?", 0, 0 },
    { K, "The ending is missing.", 0, 0 } };

static const Line CONF[] = {
    { F, "You've been following us everywhere!", 0, 0 },
    { P, "And leaving strange clues!", 0, 0 },
    { K, "You clearly know what's happening. Tell us the truth.", 0, 0 },
    { D, "I never wanted to frighten you.", EV_DRAGON_LOWER, 0 },
    { F, "Then why did you keep disappearing?", 0, 0 },
    { D, "Because I was afraid.", 0, 0 },
    { P, "Afraid of us?", 0, 0 },
    { D, "No. Afraid of what would happen if you discovered the truth.", 0, 0 } };

static const Line REV[] = {
    { D, "The castle was never an ordinary building. It was a living storybook castle.", 0, 0 },
    { D, "Every room, object, portrait and tower existed because someone had imagined its story.", 0, 0 },
    { D, "But the castle had no final chapter. I was the keeper of its stories, and I protected the final blank page.", 0, 0 },
    { D, "Whenever the castle changed its shape, it was trying to find someone who could help it complete its story.", 0, 0 },
    { D, "I did not steal the pages. I hid them from the castle's fading magic until someone capable of restoring them arrived.", 0, 0 },
    { P, "So... the castle wasn't trying to trap us?", 0, 0 },
    { D, "It was trying to tell you something.", 0, 0 },
    { K, "And you could have explained this from the beginning!", 0, 0 },
    { D, "I tried.", 0, 0 },
    { F, "When?", 0, 0 },
    { D, "The first time I said you shouldn't come here.", 0, 0 },
    { P, "THAT WAS YOUR EXPLANATION?!", 0, 0 } };

static const Line SYM1[] = {
    { D, "The castle needs a new ending. Three symbols will complete the missing page: Courage, Friendship and Wisdom.", EV_SHOW_SYMBOLS, 0 } };

static const Line SYM2[] = {
    { D, "A story is not complete until someone gives it an ending.", 0, 0 },
    { F, "Then let's make it a good one!", 0, 0 },
    { P, "One with friendship!", 0, 0 },
    { K, "And a little logic.", 0, 0 },
    { P, "And cake!", EV_LAUGH, 0 },
    { K, "Why cake?", 0, 0 },
    { P, "Every good story needs cake!", 0, 0 },
    { D, "I had almost forgotten what laughter sounded like.", EV_DRAGON_SMILE, 0 } };

static const Line SUR[] = {
    { D, "There is one thing you still don't know.", 0, 0 },
    { F, "What now?", 0, 0 },
    { D, "I was never the castle's prisoner.", 0, 0 },
    { D, "I was its storyteller.", EV_FOLD, 0 },
    { K, "Wait. That symbol...", EV_STAR_APPEAR, 0 },
    { P, "What is it?", 0, 0 },
    { K, "I think I've seen it before.", 0, EV_STAR_VANISH },
    { F, "I think this is the most extraordinary adventure we've had.", 0, 0 },
    { P, "And the strangest!", 0, 0 },
    { K, "Statistically, I agree.", 0, 0 },
    { D, "Every book has a story. But its magic lives in the friends who explore it.", 0, EV_BOOK_CLOSE } };

const Line* scene(int id, int& n)
{
#define S(arr) { n = (int)(sizeof(arr) / sizeof(arr[0])); return arr; }
    switch (id)
    {
    case SC_EXT_ARRIVAL: S(EXT)
    case SC_HALL_ENTER: S(HALL1)
    case SC_HALL_RIDDLE: S(HALL2)
    case SC_HALL_SOLVED: S(HALL3)
    case SC_LIB_ENTER: S(LIB1)
    case SC_LIB_MEMORY: S(LIBM)
    case SC_TOWER_ENTER: S(TOW1)
    case SC_TOWER_SOLVED: S(TOW2)
    case SC_CONFRONT: S(CONF)
    case SC_REVEAL: S(REV)
    case SC_SYMBOLS_INTRO: S(SYM1)
    case SC_SYMBOLS_DONE: S(SYM2)
    case SC_SURPRISE: S(SUR)
    default: n = 0; return 0;
    }
}

static const Line BB_RING[] = { { F, "Don't worry. I know exactly what I'm doing.", 0, 0 }, { K, "You said that before walking into a wall.", 0, 0 },
                                { P, "And before falling into the fountain.", 0, 0 }, { F, "Can we please focus on the adventure?", 0, 0 } };
static const Line BB_BIRD[] = { { P, "A bird! There was a tiny bird in the tower!", 0, 0 }, { K, "It appears to disapprove of excessive bell-ringing.", 0, 0 } };
static const Line BB_EYES[] = { { P, "Something was looking at us from that window!", 0, 0 }, { F, "Probably a very shy butler.", 0, 0 } };
static const Line BB_CHA[] = { { P, "Excuse me! I was sitting there!", 0, 0 }, { K, "Technically, you were attempting to sit there.", 0, 0 } };
static const Line BB_CHB[] = { { P, "I think that chair is afraid of me.", 0, 0 }, { K, "Or perhaps it has excellent judgment.", 0, 0 } };
static const Line BB_FACE[] = { { F, "Why is that painting staring at me?", 0, 0 }, { K, "Perhaps it recognizes poor decision-making.", 0, 0 } };
static const Line BB_FIRE[] = { { P, "It jumped out at me! The fire jumped out at me!", 0, 0 }, { K, "Remarkable. A fireplace with opinions.", 0, 0 } };
static const Line BB_MIRH[] = { { P, "My reflection is waving by itself!", 0, 0 }, { K, "I did not make it do that.", 0, 0 } };
static const Line BB_CLOCK[] = { { K, "The hands move in both directions. Fascinating.", 0, 0 }, { P, "What time is it?", 0, 0 }, { K, "Somewhere between 'once upon a time' and 'happily ever after'.", 0, 0 } };
static const Line BB_WRONG[] = { { K, "Hmm. That one does not answer the riddle. Think about what wakes with the sun.", 0, 0 } };
static const Line BB_NEAR[] = { { F, "I'm sure it's one of the three. I just don't know which.", 0, 0 }, { K, "That is called guessing, Flick.", 0, 0 } };
static const Line BB_FOLLOW[] = { { P, "I think that book is following me.", 0, 0 }, { K, "Books do not follow people.", 0, 0 }, { K, "...Apparently, some do.", 0, 0 } };
static const Line BB_CHAT[] = { { K, "Interesting. It appears to be communicating.", 0, 0 }, { P, "What is it saying?", 0, 0 }, { K, "I have absolutely no idea.", 0, 0 } };
static const Line BB_DUST[] = { { F, "Bless you!", 0, 0 }, { K, "It is a book. It cannot be blessed.", 0, 0 } };
static const Line BB_MOUSE[] = { { K, "A tiny room! Remarkable craftsmanship.", 0, 0 }, { P, "Who lives there?", 0, 0 }, { K, "Someone with excellent taste in teacups.", 0, 0 } };
static const Line BB_SHELF[] = { { F, "The bookshelf just slid sideways!", 0, 0 }, { K, "Nothing behind it. Only dust and mystery.", 0, 0 } };
static const Line BB_CLUE[] = { { K, "A clue about the order of events. I should remember this.", 0, 0 } };
static const Line BB_PEND[] = { { K, "Please stop poking the pendulum.", 0, 0 }, { F, "It's more fun when it's faster!", 0, 0 } };
static const Line BB_GEAR[] = { { K, "Careful. That gear is part of a larger mechanism.", 0, 0 } };
static const Line BB_MIRT[] = { { P, "My reflection waved at me!", 0, 0 }, { F, "Hi, me!", 0, 0 } };
static const Line BB_JAM[] = { { K, "That gear is jammed. The one before it must be set first.", 0, 0 } };
static const Line BB_LOCK[] = { { K, "It is locked. We must be missing something.", 0, 0 } };

const Line* banter(int id, int& n)
{
    switch (id)
    {
    case B_BELL_FIRST: S(BB_RING)
    case B_BIRD: S(BB_BIRD)
    case B_EYES: S(BB_EYES)
    case B_CHAIR_A: S(BB_CHA)
    case B_CHAIR_B: S(BB_CHB)
    case B_PORTRAIT_FACE: S(BB_FACE)
    case B_FIREPLACE: S(BB_FIRE)
    case B_MIRROR_HALL: S(BB_MIRH)
    case B_CLOCK: S(BB_CLOCK)
    case B_WRONG_PORTRAIT: S(BB_WRONG)
    case B_RIGHT_NEAR: S(BB_NEAR)
    case B_BOOK_FOLLOW: S(BB_FOLLOW)
    case B_BOOK_CHATTY: S(BB_CHAT)
    case B_DUST: S(BB_DUST)
    case B_MOUSEHOLE: S(BB_MOUSE)
    case B_SHELF: S(BB_SHELF)
    case B_CLUE_FOUND: S(BB_CLUE)
    case B_PENDULUM: S(BB_PEND)
    case B_GEAR: S(BB_GEAR)
    case B_MIRROR_TOWER: S(BB_MIRT)
    case B_GEAR_JAM: S(BB_JAM)
    case B_LOCKED_DOOR: S(BB_LOCK)
    default: n = 0; return 0;
    }
}
}
