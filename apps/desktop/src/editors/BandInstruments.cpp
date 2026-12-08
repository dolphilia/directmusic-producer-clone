#include "BandInstruments.h"
#include "../playback/HalionPresetCatalog.h"
#include "../appearance/ClassicContextMenu.h"
#include <array>
#include <cstdlib>

namespace desktop {
namespace {
// General MIDI program names and GS bank/program entries used by Producer.
constexpr const char* families[]{
    "Piano", "Chrom. Perc.", "Organ", "Guitar", "Bass", "Orchestral", "Ensemble", "Brass",
    "Reed", "Pipe", "Synth Lead", "Synth Pad", "Synth SFX", "Ethnic Misc.", "Percussive", "SFX"
};
constexpr const char* programs[]{
    "Piano 1", "Piano 2", "Piano 3", "Honky-tonk", "E.Piano 1", "E.Piano 2", "Harpsichord", "Clav.",
    "Celesta", "Glockenspiel", "Music Box", "Vibraphone", "Marimba", "Xylophone", "Tubular-bell", "Santur",
    "Organ 1", "Organ 2", "Organ 3", "Church Org.1", "Reed Organ", "Accordion Fr", "Harmonica", "Bandoneon",
    "Nylon-str.Gt", "Steel-str.Gt", "Jazz Gt.", "Clean Gt.", "Muted Gt.", "Overdrive Gt.", "DistortionGt", "Gt.Harmonics",
    "Acoustic Bs.", "Fingered Bs.", "Picked Bs.", "Fretless Bs.", "Slap Bass 1", "Slap Bass 2", "Synth Bass 1", "Synth Bass 2",
    "Violin", "Viola", "Cello", "Contrabass", "Tremolo Str", "PizzicatoStr", "Harp", "Timpani",
    "Strings", "Slow Strings", "Syn.Strings1", "Syn.Strings2", "Choir Aahs", "Voice Oohs", "SynVox", "Orchestrahit",
    "Trumpet", "Trombone", "Tuba", "MutedTrumpet", "French Horns", "Brass 1", "Synth Brass1", "Synth Brass2",
    "Soprano Sax", "Alto Sax", "Tenor Sax", "Baritone Sax", "Oboe", "English Horn", "Bassoon", "Clarinet",
    "Piccolo", "Flute", "Recorder", "Pan Flute", "Bottle Blow", "Shakuhachi", "Whistle", "Ocarina",
    "Square Wave", "Saw Wave", "Syn.Calliope", "Chiffer Lead", "Charang", "Solo Vox", "5th Saw Wave", "Bass & Lead",
    "Fantasia", "Warm Pad", "Polysynth", "Space Voice", "Bowed Glass", "Metal Pad", "Halo Pad", "Sweep Pad",
    "Ice Rain", "Soundtrack", "Crystal", "Atmosphere", "Brightness", "Goblin", "Echo Drops", "Star Theme",
    "Sitar", "Banjo", "Shamisen", "Koto", "Kalimba", "Bagpipe", "Fiddle", "Shanai",
    "Tinkle Bell", "Agogo", "Steel Drums", "Woodblock", "Taiko", "Melo. Tom 1", "Synth Drum", "Reverse Cym.",
    "Gt.FretNoise", "Breath Noise", "Seashore", "Bird", "Telephone 1", "Helicopter", "Applause", "Gun Shot",
};
struct Patch { std::uint32_t code; const char* name; };
constexpr Patch drumKits[]{
    {0x80000000u, "Standard"}, {0x80000008u, "Room"}, {0x80000010u, "Power"},
    {0x80000018u, "Electronic"}, {0x80000019u, "TR-808"}, {0x80000020u, "Jazz"},
    {0x80000028u, "Brush"}, {0x80000030u, "Orchestra"}, {0x80000038u, "SFX"},
};
constexpr Patch gsVariations[]{
    {0x80000u, "Piano 1w"}, {0x100000u, "Piano 1d"}, {0x80001u, "Piano 2w"},
    {0x80002u, "Piano 3w"}, {0x80003u, "Honky-tonk w"}, {0x80004u, "Detuned EP 1"},
    {0x100004u, "E.Piano 1w"}, {0x180004u, "60's E.Piano"}, {0x80005u, "Detuned EP 2"},
    {0x100005u, "E.Piano 2w"}, {0x80006u, "Coupled Hps."}, {0x100006u, "Harpsi.w"},
    {0x180006u, "Harpsi.o"}, {0x8000bu, "Vib.w"}, {0x8000cu, "Marimba w"},
    {0x8000eu, "Church Bell"}, {0x9000eu, "Carillon"}, {0x80010u, "Detuned Or.1"},
    {0x100010u, "60's Organ 1"}, {0x200010u, "Organ 4"}, {0x80011u, "Detuned Or.2"},
    {0x200011u, "Organ 5"}, {0x80013u, "Church Org.2"}, {0x100013u, "Church Org.3"},
    {0x80015u, "Accordion It"}, {0x80018u, "Ukelele"}, {0x100018u, "Nylon Gt.o"},
    {0x200018u, "Nylon Gt.2"}, {0x80019u, "12-str.Gt"}, {0x100019u, "Mandolin"},
    {0x8001au, "Hawaiian Gt."}, {0x8001bu, "Chorus Gt."}, {0x8001cu, "Funk Gt."},
    {0x10001cu, "Funk Gt.2"}, {0x8001eu, "Feedback Gt."}, {0x8001fu, "Gt. Feedback"},
    {0x10026u, "SynthBass101"}, {0x80026u, "Synth Bass 3"}, {0x80027u, "Synth Bass 4"},
    {0x100027u, "Rubber Bass"}, {0x80028u, "Slow Violin"}, {0x80030u, "Orchestra"},
    {0x80032u, "Syn.Strings3"}, {0x200034u, "Choir Aahs 2"}, {0x10039u, "Trombone 2"},
    {0x1003cu, "French Horns 2"}, {0x8003du, "Brass 2"}, {0x8003eu, "Synth Brass3"},
    {0x10003eu, "AnalogBrass1"}, {0x8003fu, "Synth Brass4"}, {0x10003fu, "AnalogBrass2"},
    {0x10050u, "Square"}, {0x80050u, "Sine Wave"}, {0x10051u, "Saw"},
    {0x80051u, "Doctor Solo"}, {0x10062u, "SynMallet"}, {0x10066u, "Echo Bell"},
    {0x20066u, "Echo Pan"}, {0x10068u, "Sitar 2"}, {0x8006bu, "Taisho Koto"},
    {0x80073u, "Castanets"}, {0x80074u, "Concert BD"}, {0x80075u, "Melo. Tom 2"},
    {0x80076u, "808 Tom"}, {0x90076u, "Elec Perc"}, {0x10078u, "Gt.Cut Noise"},
    {0x20078u, "String Slap"}, {0x10079u, "Fl.Key Click"}, {0x1007au, "Rain"},
    {0x2007au, "Thunder"}, {0x3007au, "Wind"}, {0x4007au, "Stream"},
    {0x5007au, "Bubble"}, {0x1007bu, "Dog"}, {0x2007bu, "Horse-Gallop"},
    {0x3007bu, "Bird 2"}, {0x1007cu, "Telephone 2"}, {0x2007cu, "DoorCreaking"},
    {0x3007cu, "Door"}, {0x4007cu, "Scratch"}, {0x5007cu, "Windchime"},
    {0x1007du, "Car-Engine"}, {0x2007du, "Car-Stop"}, {0x3007du, "Car-Pass"},
    {0x4007du, "Car-Crash"}, {0x5007du, "Siren"}, {0x6007du, "Train"},
    {0x7007du, "Jetplane"}, {0x8007du, "Starship"}, {0x9007du, "Burst Noise"},
    {0x1007eu, "Laughing"}, {0x2007eu, "Screaming"}, {0x3007eu, "Punch"},
    {0x4007eu, "Heart Beat"}, {0x5007eu, "Footsteps"}, {0x1007fu, "Machine Gun"},
    {0x2007fu, "Lasergun"}, {0x3007fu, "Explosion"},
};
const char* patchName(std::uint32_t patch) {
    if(patch<128)return programs[patch];
    if(patch&0x80000000u){for(const auto& kit:drumKits)if(kit.code==patch)return kit.name;}
    else for(const auto& entry:gsVariations)if(entry.code==patch)return entry.name;
    return nullptr;
}
}
juce::String bandPatchName(const producer::formats::directmusic::BandInstrument& instrument) {
    const auto patch=instrument.patch;
    if(instrument.collection)return "DLS ("+juce::String(patch&127u)+")";
    if(instrument.halionProgram)return juce::String::fromUTF8(instrument.halionProgram->name.c_str());
    if(const auto* name=patchName(patch))return name;
    return (patch&0x80000000u?"Drum ":"Program ")+juce::String((patch&127u)+1);
}
juce::String bandPanName(int value) {
    if(value==63)return "C";
    return (value<63?"L":"R")+juce::String(std::abs(value-63));
}
void setStandardBandPatch(producer::formats::directmusic::BandInstrument& value,std::uint32_t patch) {
    // Assigning a kit to an initial Standard channel enables zero transpose.
    if(value.patch==0x80000000u&&!value.collection&&!(value.flags&0x82u)&&value.transpose.value_or(0)==0){
        value.transpose=0;
        value.flags|=0x80u;
    }
    value.patch=patch;
    value.collection.reset();
    value.halionProgram.reset();
    value.flags=(value.flags&~0x1700u)|0x1003u|((patch&0x007f7f00u)?0x200u:0x100u);
}
void setHalionBandProgram(producer::formats::directmusic::BandInstrument& value,
    producer::formats::directmusic::HalionProgramReference reference,int gmNumber){
    const auto gm=halionGmMidiProgram(gmNumber);
    const auto kit=gmNumber>=129&&gmNumber<=135;
    const auto fallback=kit?0x80000000u:gm?static_cast<std::uint32_t>(*gm):value.collection?0u:value.patch;
    setStandardBandPatch(value,fallback);
    if(reference.location.empty()&&gm)return; // A registered Sonic GM number already identifies the Program.
    value.halionProgram=std::move(reference);
}
juce::String bandGmSoundName(const producer::formats::directmusic::BandInstrument& instrument,const BandSoundNames& names){
    if(instrument.collection||instrument.halionProgram||instrument.patch>=128)return {};
    const auto found=names.find(static_cast<std::uint8_t>(instrument.patch));
    return found==names.end()?juce::String{}:found->second;
}

MenuModel bandPatchMenu(bool percussion, std::vector<std::uint32_t>& choices,const BandSoundNames& gmSounds,
                        bool halionPrograms) {
    MenuModel menu;
    const auto add=[&](MenuModel& target,std::uint32_t patch,const char* name){
        choices.push_back(patch);
        target.addItem(static_cast<int>(choices.size()),name);
    };
    if(halionPrograms){
        menu.addItem(bandHalionProgram,juce::String::fromUTF8("HALion Programs…"));
        menu.addSeparator();
    }
    if(!percussion&&!gmSounds.empty()){
        MenuModel names;
        for(const auto& [program,name]:gmSounds)add(names,program,name.toRawUTF8());
        menu.addSubMenu("HALion Sonic",names);
        menu.addSeparator();
    }
    if(percussion){
        for(const auto& kit:drumKits)add(menu,kit.code,kit.name);
    }else for(unsigned family=0;family<std::size(families);++family){
        MenuModel category,variations;
        for(const auto& entry:gsVariations)if((entry.code&127u)/8==family)add(variations,entry.code,entry.name);
        if(variations.getNumItems()){
            category.addSubMenu("GS",variations);
            category.addSeparator();
        }
        for(unsigned program=family*8;program<(family+1)*8;++program)add(category,program,programs[program]);
        menu.addSubMenu(families[family],category);
    }
    menu.addSeparator();
    menu.addItem(bandOtherDls,"Other DLS...");
    return menu;
}

namespace {
ClassicContextMenu::Style bandPatchStyle(bool percussion) {
    return {.standard=true,.minimumWidth=percussion?160:168,.fontHeight=13,.escapeClosesMenu=true};
}
}

void openBandPatchMenu(ClassicContextMenu& popup, void* owner, sequence::Rect anchor,
                       const MenuModel& menu, bool percussion, std::function<void(int)> perform) {
    popup.openNative(owner, anchor, menu, "Band instrument menu", "PRODUCER_BAND_INSTRUMENT_MENU_SURFACE_FAILURE",
        bandPatchStyle(percussion), {}, std::move(perform));
}
}
