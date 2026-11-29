/* The labels at the top of the map (see top_labels.h). */
#include "top_labels.h"

#include "phases.h"

#include <stdio.h>

int top_labels(TopLabel out[TOP_LABELS_MAX]) {
    int n = 0;
    if (gh->gameMaster) out[n++] = (TopLabel){ "GM MODE", HUD_ACCENT_GREY };
    if (gh->testMode) out[n++] = (TopLabel){ "TEST MODE", HUD_ACCENT_GOLD };
    if (phases_label(out[n].text, sizeof(out[n].text))) {
        out[n].accent = gh->phase == PHASE_RESOLVE ? HUD_ACCENT_RED : HUD_ACCENT_BLUE;
        n++;
    }
    return n;
}
