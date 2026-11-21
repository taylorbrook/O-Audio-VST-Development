// Stage 3.2 T1 (P1 identity baseline). Compiles the HEAD (3.1, 6e442aa4 tree)
// computeInfoRevision body VERBATIM (extracted with awk from
// `git show HEAD:plugins/O-simpleDrumMachine/Source/PluginEditor.cpp`, see
// info-revision.txt) against a minimal PadInfo shim, and prints the hash for
// four fixed input tables. Wave 2 P14 feeds the same tables to the moved
// Source/InfoRevision.h helper and must reproduce these values exactly.
#include <array>
#include <cstdint>
#include <cstdio>
namespace juce { using uint32 = std::uint32_t; }
enum class PadState { Ready, Loading, Missing };   // SamplePool.h:147 order
struct PadInfo { PadState state = PadState::Ready; int errorCount = 0; juce::uint32 generation = 0; };
using PadInfoTable = std::array<PadInfo, 16>;
struct OSimpleDrumMachineAudioProcessorEditor { static int computeInfoRevision (const PadInfoTable&, juce::uint32) noexcept; };
#include HEAD_FN
static void emit (const char* name, const PadInfoTable& t, juce::uint32 epoch)
{
    std::printf ("%s epoch=%u pads=", name, epoch);
    for (auto& p : t) std::printf ("[%d,%u,%d]", (int) p.state, p.generation, p.errorCount);
    std::printf (" -> revision=%d\n", OSimpleDrumMachineAudioProcessorEditor::computeInfoRevision (t, epoch));
}
int main()
{
    PadInfoTable t {};
    // V1: the 3.1 UI stub getPadInfo table (generic-overrides.json natives/getPadInfo), epoch 1
    const char st[] = "RRRRRRRLRMRRRRRR"; const unsigned g[] = {1,1,1,1,1,1,1,0,1,0,1,1,0,1,1,1};
    for (int k = 0; k < 16; ++k) { t[k].state = st[k]=='R'?PadState::Ready:st[k]=='L'?PadState::Loading:PadState::Missing; t[k].generation = g[k]; t[k].errorCount = k==13 ? 1 : 0; }
    emit ("V1-stub31", t, 1);
    // V2: all Ready, gen 0, errorCount 0, epoch 0
    t = {}; emit ("V2-zero", t, 0);
    // V3: state k%3, gen k+1, errorCount k, epoch 0xdeadbeef
    for (int k = 0; k < 16; ++k) { t[k].state = (PadState) (k % 3); t[k].generation = (juce::uint32) k + 1; t[k].errorCount = k; }
    emit ("V3-pattern", t, 0xdeadbeefu);
    // V4: all Missing, gen 0xffffffff, errorCount INT32_MAX, epoch 7
    for (auto& p : t) { p.state = PadState::Missing; p.generation = 0xffffffffu; p.errorCount = 0x7fffffff; }
    emit ("V4-extreme", t, 7);
}
