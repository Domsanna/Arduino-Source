/*  Egg Feedback
 *
 *  From: https://github.com/PokemonAutomation/
 *
 */

#ifndef PokemonAutomation_PokemonBDSP_EggFeedback_H
#define PokemonAutomation_PokemonBDSP_EggFeedback_H

#include "CommonFramework/Tools/VideoStream.h"
#include "NintendoSwitch/Controllers/Procon/NintendoSwitch_ProController.h"

namespace PokemonAutomation{
namespace NintendoSwitch{
namespace PokemonBDSP{


void hatch_egg(VideoStream& stream, ProControllerContext& context);
void hatch_party(VideoStream& stream, ProControllerContext& context, size_t eggs = 5);

//  Spin until an egg starts hatching, then hatch it and return to the overworld.
//  Returns false if no egg started hatching within "max_spin".
bool hatch_egg(VideoStream& stream, ProControllerContext& context, Milliseconds max_spin);

//  Hatch the eggs in the party, up to "max_eggs". Wait at most "first_egg_timeout"
//  for the first egg and at most "next_egg_timeout" for each one after it.
//  Stop early when no more eggs hatch, so a column that is not full of eggs
//  does not stop the program. Returns the number of eggs hatched.
size_t hatch_party(
    VideoStream& stream, ProControllerContext& context,
    Milliseconds first_egg_timeout, Milliseconds next_egg_timeout,
    size_t max_eggs = 5
);

void withdraw_1st_column_from_overworld(VideoStream& stream, ProControllerContext& context);
void deposit_party_to_column(VideoStream& stream, ProControllerContext& context, uint8_t column);
void swap_party(VideoStream& stream, ProControllerContext& context, uint8_t current_column);


void release(VideoStream& stream, ProControllerContext& context);



}
}
}
#endif
