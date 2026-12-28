#include "rules.h"
#include "../names.h"
#include "../player/bones.h"

uint32_t talent_name(HasTalent t)
{
    static const char *const NAME[] = {
        "Amazing1stVolley",
        "ApproachShotsExpert",
        "BetterOnLongRallies",
        "BrutalVolley",
        "CrushingPassingShot",
        "DieselHardHitter",
        "DieselReturner",
        "DieselServer",
        "DropShotArtist",
        "Fatality",
        "FocusService",
        "HighlyFlammable",
        "InsideOutMaster",
        "InstantRocket",
        "LowVolleySpecialist",
        "PassingShotSniper",
        "PowerfulShotCounter",
        "ReachSwingsExpert",
        "ReturnServeCounter",
        "SemiVolleyKing",
        "ServeStickBerserker",
        "SliceInvasion",
        "SmellOfBlood",
        "SpinServeMaster",
        "TenaciousCockroach",
        "TopSpinInvasion",
        "VolleyShotsArtist",
        "WrongFootExpert",
    };
    return name_sum(NAME[t]);
}

ClipTag clip_tag(ClipIs c)
{
    static const ClipTag TAG[] = {
        { NAME_MOVE_TO_NET, NAME_YES },
        { NAME_PROPERTIES, 0x58BBBB96 },
        { NAME_PROPERTIES, 0xA9D09C8D },
        { NAME_SWING_CATEGORY, NAME_FATALITY },
        { NAME_SWING_CATEGORY, NAME_FLAT_GOOD_REACH },
        { NAME_SWING_CATEGORY, NAME_VOLLEY_REFLEX },
    };
    return TAG[c];
}

float curve_through(float x, const float *point, int count)
{
    const float *from = NULL;
    for (int i = 0; i + 1 < count; ++i) {
        const float *p = &point[2 * i];
        if (p[0] == p[2]) continue; // a jump
        if (from && p[0] > x) break;
        from = p;
    }
    const float width = from[2] - from[0], past = at_least(at_most(x - from[0], width), 0.0f);
    return between(from[1], from[3], past / width);
}

float along(const Curve *c, float x) { return c->count ? curve_through(x, c->point, c->count) : 0.0f; }

float mix(float a, float b, float share) { return between(a, b, within(share, 0.0f, 1.0f)); }

float by_ease_in_two(float ease, float hard, float nearly_usual, float usual, float easy)
{
    if (ease < 0.8f) return mix(hard, nearly_usual, curve(ease, 0, 0, 0.8, 1));
    return mix(usual, easy, curve(ease, 0.8, 0, 1, 1));
}

float hits_in_rally(const Among *a) { return a->match->rally_hits; }

float reaching(const Among *a, float usual, float expert)
{
    return a->mark[CLIP_REACHES] ? mix(usual, expert, a->skill[HAS_REACH_SWINGS_EXPERT]) : 0.0f;
}
