/*  Egg Feedback
 *
 *  From: https://github.com/PokemonAutomation/
 *
 */

#include "CommonFramework/Exceptions/OperationFailedExceptionWithScreenshot.h"
#include "CommonFramework/VideoPipeline/VideoFeed.h"
#include "CommonTools/Async/InferenceRoutines.h"
#include "CommonTools/VisualDetectors/FrozenImageDetector.h"
#include "CommonTools/VisualDetectors/ImageMatchDetector.h"
#include "NintendoSwitch/Commands/NintendoSwitch_Commands_PushButtons.h"
#include "PokemonBDSP/PokemonBDSP_Settings.h"
#include "PokemonBDSP/Inference/PokemonBDSP_DialogDetector.h"
#include "PokemonBDSP/Inference/PokemonBDSP_SelectionArrow.h"
#include "PokemonBDSP/Programs/PokemonBDSP_GameNavigation.h"
#include "PokemonBDSP_EggRoutines.h"
#include "PokemonBDSP_EggFeedback.h"

namespace PokemonAutomation{
namespace NintendoSwitch{
namespace PokemonBDSP{



void hatch_egg(VideoStream& stream, ProControllerContext& context){
    if (!hatch_egg(stream, context, 8min)){
        OperationFailedExceptionWithScreenshot::fire(
            ErrorReportMode::SEND_ERROR_REPORT,
            "No hatch detected after 8 minutes of spinning.",
            stream
        );
    }
}
bool hatch_egg(VideoStream& stream, ProControllerContext& context, Milliseconds max_spin){
    //  Spin until egg starts hatching.
    do{
        context.wait_for_all_requests();
        ShortDialogWatcher dialog;
        FrozenImageDetector frozen(COLOR_CYAN, {0, 0, 1, 0.5}, std::chrono::seconds(10), 20);
        if (dialog.detect(stream.video().snapshot())){
            stream.log("Egg is hatching!");
            break;
        }

        int ret = run_until<ProControllerContext>(
            stream, context,
            [max_spin](ProControllerContext& context){
                egg_spin(context, false, max_spin);
            },
            {
                {dialog},
                {frozen},
            }
        );
        switch (ret){
        case 0:
            stream.log("Egg is hatching!");
            break;
        case 1:
            OperationFailedExceptionWithScreenshot::fire(
                ErrorReportMode::SEND_ERROR_REPORT,
                "Frozen screen detected!",
                stream
            );
        default:
            return false;
        }
    }while (false);


    //  Hatch the egg.
    VideoSnapshot overworld = stream.video().snapshot();
//    overworld.save("test-0.png");
    {
        pbf_mash_button(context, BUTTON_B, 10000ms);
        context.wait_for_all_requests();

        ShortDialogWatcher dialog;
        int ret = wait_until(
            stream, context, std::chrono::seconds(30),
            {{dialog}}
        );
        if (ret < 0){
            OperationFailedExceptionWithScreenshot::fire(
                ErrorReportMode::SEND_ERROR_REPORT,
                "End of hatch not detected after 30 seconds.",
                stream
            );
        }
        stream.log("Egg finished hatching.");
        pbf_mash_button(context, BUTTON_B, 1000ms);
    }

    //  Return to overworld.
    while (true){
        context.wait_for_all_requests();

        //  Wait for steady state and read it again.
        context.wait_for(std::chrono::milliseconds(200));
        ImageMatchWatcher matcher(overworld.frame, {0.10, 0.10, 0.80, 0.60}, 100);
        SelectionArrowFinder arrow(stream.overlay(), {0.50, 0.60, 0.30, 0.20}, COLOR_GREEN);
        int ret = wait_until(
            stream, context, std::chrono::seconds(30),
            {
                {matcher},
                {arrow},
            }
        );
        switch (ret){
        case 0:
            stream.log("Returned to overworld.");
            return true;
        case 1:
            throw UserSetupError(stream.logger(), "Detected prompt. Please turn off nicknaming.");
        default:
            stream.log("Failed to detect overworld after 30 seconds. Did day/night change?", COLOR_RED);
//            pbf_mash_button(context, BUTTON_ZL, 30000ms);
            return true;
        }
    }
}
void hatch_party(VideoStream& stream, ProControllerContext& context, size_t eggs){
    for (size_t c = 0; c < eggs; c++){
        hatch_egg(stream, context);
    }
}
size_t hatch_party(
    VideoStream& stream, ProControllerContext& context,
    Milliseconds first_egg_timeout, Milliseconds next_egg_timeout,
    size_t max_eggs
){
    size_t hatched = 0;
    while (hatched < max_eggs){
        Milliseconds timeout = hatched == 0 ? first_egg_timeout : next_egg_timeout;
        if (!hatch_egg(stream, context, timeout)){
            break;
        }
        hatched++;
        stream.log("Hatched " + std::to_string(hatched) + " egg(s) in this batch.");
    }
    if (hatched == 0){
        stream.log(
            "No egg hatched. Either this column has no eggs or the step count is set too low.",
            COLOR_RED
        );
    }else if (hatched < max_eggs){
        stream.log("No more eggs hatched. Assuming the rest of the column is not eggs.", COLOR_ORANGE);
    }
    return hatched;
}

void withdraw_1st_column_from_overworld(VideoStream& stream, ProControllerContext& context){
    const Milliseconds BOX_SCROLL_DELAY = GameSettings::instance().BOX_SCROLL_DELAY0;
    const Milliseconds BOX_PICKUP_DROP_DELAY = GameSettings::instance().BOX_PICKUP_DROP_DELAY0;
    overworld_to_box(stream, context);
    pbf_press_button(context, BUTTON_Y, 160ms, 400ms);
    pbf_press_button(context, BUTTON_Y, 160ms, 400ms);
    pickup_column(context);
    pbf_move_right_joystick(context, {-1, 0}, 160ms, BOX_SCROLL_DELAY);
    pbf_move_right_joystick(context, {0, -1}, 160ms, BOX_SCROLL_DELAY);
    pbf_press_button(context, BUTTON_ZL, 160ms, BOX_PICKUP_DROP_DELAY);
    box_to_overworld(stream, context);
}
void deposit_party_to_column(VideoStream& stream, ProControllerContext& context, uint8_t column){
    overworld_to_box(stream, context);
    deposit_party_to_column_in_box(context, column);
}
void swap_party(VideoStream& stream, ProControllerContext& context, uint8_t current_column){
    overworld_to_box(stream, context);
    swap_party_in_box(context, current_column);
    box_to_overworld(stream, context);
}



void release(VideoStream& stream, ProControllerContext& context){
    pbf_press_button(context, BUTTON_ZL, 160ms, 400ms);
    pbf_move_right_joystick(context, {0, +1}, 160ms, 240ms);
    pbf_move_right_joystick(context, {0, +1}, 160ms, 240ms);
    pbf_press_button(context, BUTTON_ZL, 160ms, 840ms);
    pbf_move_right_joystick(context, {0, -1}, 160ms, 240ms);

    ShortDialogDetector detector;
    for (size_t c = 0; c < 3; c++){
        context.wait_for_all_requests();
        if (!detector.detect(stream.video().snapshot())){
            return;
        }
        pbf_press_button(context, BUTTON_ZL, 160ms, 840ms);
    }
    OperationFailedExceptionWithScreenshot::fire(
        ErrorReportMode::SEND_ERROR_REPORT,
        "Unexpected dialogs when releasing.",
        stream
    );
}





}
}
}
