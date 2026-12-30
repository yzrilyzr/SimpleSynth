#include "SimpleSynthWindow.h"

#include <cfloat>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <memory>
#include <mutex>
#include <shared_mutex>

#include "MenuRegister.hpp"
#include "MixerSequence.h"
#include "ProjectObject.h"
#include "SimpleSynth.h"
#include "SimpleSynthProject.h"
#include "SynthUtil.h"
#include "array/Array.hpp"
#include "dsp/Chorus.h"
#include "dsp/Freeverb.h"
#include "dsp/RMSCompute.h"
#include "events/ChannelEvent.h"
#include "imgui.h"
#include "instrument/ChipInstrument.h"
#include "instrument/DLSFormatInstrument.h"
#include "instrument/SF2FormatInstrument.h"
#include "instrument/SimpleMIDIInstrument.h"
#include "interface/IChannel.h"
#include "interface/IMixer.h"
#include "interface/NoteTuning.h"
#include "io/FileInputStream.h"
#include "lang/Exception.h"
#include "lang/String.h"
#include "tuning/EqualTemperament.h"
#include "tuning/JustIntonation.h"
#include "tuning/Kirnberger.h"
#include "tuning/Meantone.h"
#include "tuning/Pythagorean.h"
#include "tuning/Vallotti.h"
#include "tuning/Werckmeister.h"
#include "tuning/Young.h"
#include "util/ClassRegister.h"
#include "util/Lang.h"
#include "yzrutil.h"

using namespace yzrilyzr_array;

using namespace yzrilyzr_simplesynth;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_util;
using namespace yzrilyzr_io;
using namespace yzrilyzr_collection;
using namespace yzrilyzr_lang;

yzrilyzr_dsp::RingBuffer<float> cpuLoadHistory;

void fileOpenWindow(CurrentProjectContext &ctx) {
    IMixer &mixer = *ctx.mixer;
    ImGui::Begin(ctx.LANG.getc("window.play_file.title"));
    ImGui::Text(ctx.LANG.getc("window.play_file.hint"));
    static char text[1024 * 16] = "";
    ImGui::InputTextMultiline("##source", text, IM_ARRAYSIZE(text), ImVec2(-FLT_MIN, ImGui::GetTextLineHeight() * 16), ImGuiInputTextFlags_AllowTabInput);
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload *payload = ImGui::AcceptDragDropPayload("FILE_PATHS")) {
            const char *filePath = (const char *)payload->Data;
            memcpy(text, filePath, strlen(filePath));
        }
    }
    if (ImGui::Button(ctx.LANG.getc("window.play_file.open"))) {
        String filePathText(text, UTF8);
        File file(filePathText);
        String filePath = file.getAbsolutePath();
        if (filePath.startsWith("\"") && filePath.endsWith("\"")) {
            file = File(filePath.substring(1, filePath.length() - 1));
        }
        String fileName = file.getName().toLowerCase();
        if (file.exists()) {
            bool isMID = fileName.endsWith(".mid");
            bool isXM = fileName.endsWith(".xm");
            bool isMO3 = fileName.endsWith(".mo3");
            if (isMID || isXM || isMO3) {
                try {
                    FileInputStream fis(file);
                    u_sp<MixerSequence> seq = nullptr;
                    if (isMID)
                        seq = SynthUtil::parseMIDI(fis);
                    else if (isXM)
                        seq = SynthUtil::parseXM(fis);
                    else if (isMO3)
                        seq = SynthUtil::parseMO3(fis)[0];
                    if (seq == nullptr) throw Exception("File read error");
                    seq->postToMixer(&mixer, 0, String("IMGUI_PLAY: ") + fileName);
                } catch (Exception e) {
                    std::cout << e.what() << std::endl;
                }
            }
        }
    }
    ImGui::End();
}

void mainMenuBar(const char *name, MenuRegister &np, CurrentProjectContext &ctx) {
    if (ImGui::BeginMenu(name)) {
        for (const auto &category : np.regObjects) {
            bool a = category.first.empty();
            if (a || ImGui::BeginMenu((np.categoryToShowCategory[category.first] + "##").c_str(UTF8))) {
                for (const auto &entry : category.second) {
                    if (ImGui::MenuItem(entry.showName.c_str(UTF8))) {
                        ProjectObject *proj = new ProjectObject();
                        proj->name = entry.name;
                        proj->showName = entry.showName;
                        proj->category = entry.category;
                        proj->paramRegPtr = spsc<ClassRegister>(entry.cfunc());
                        proj->paramRegPtr->registerParams();
                        proj->renderFunc = entry.rfunc;
                        proj->enableOriginalRender = entry.enableOriginalRender;
                        ctx.objects.add(proj);
                    }
                }
                if (!a) ImGui::EndMenu();
            }
        }
        ImGui::EndMenu();
    }
}

void instrumentSourceWindow(CurrentProjectContext &ctx) {
    IMixer &mixer = *ctx.mixer;
    static File folderPath("instrument");
    static Array<File> fileList;
    static bool initRefresh = true;
    static int select = -1;
    ImGui::Begin(ctx.LANG.getc("window.instrument.title"));
    if (ImGui::Button(ctx.LANG.getc("window.instrument.refresh")) || initRefresh) {
        initRefresh = false;
        if (!folderPath.exists()) folderPath.mkdirs();
        fileList = folderPath.listFiles();
        fileList = Arrays::copyOf(fileList, fileList.length + 2);
        fileList[fileList.length - 2] = (File(ctx.LANG.get("window.instrument.default")));
        fileList[fileList.length - 1] = (File(ctx.LANG.get("window.instrument.chip")));
    }
    if (ImGui::BeginListBox(ctx.LANG.getc("window.instrument.list_title"))) {
        int i = 0;
        for (const auto &file : fileList) {
            if (ImGui::Selectable(file.getName().c_str(UTF8), select == i)) {
                select = i;
                File &f = fileList[i];
                String n = f.getName();
                if (n == ctx.LANG.get("window.instrument.default")) {
                    mixer.getGlobalConfig().setInstrumentProvider(mksp<SimpleMIDIInstrument>());
                } else if (n == ctx.LANG.get("window.instrument.chip")) {
                    mixer.getGlobalConfig().setInstrumentProvider(mksp<ChipInstrument>());
                } else if (n.endsWith(".sf2")) {
                    mixer.getGlobalConfig().setInstrumentProvider(mksp<SF2FormatInstrument>(FileInputStream(f)));
                } else if (n.endsWith(".dls")) {
                    mixer.getGlobalConfig().setInstrumentProvider(mksp<DLSFormatInstrument>(FileInputStream(f)));
                }
            }
            i++;
        }
        ImGui::EndListBox();
    }
    ImGui::End();
}
void objectToStringWindow(CurrentProjectContext &ctx) {
    ImGui::Begin(ctx.LANG.getc("window.objtostring.title"));
    static char text[1048576] = "";
    ImGui::InputTextMultiline("##tostring", text, IM_ARRAYSIZE(text), ImVec2(-FLT_MIN, ImGui::GetTextLineHeight() * 16), ImGuiInputTextFlags_AllowTabInput);
    if (ctx.finalProcessor) {
        String string = ctx.finalProcessor->toString();
        strcpy(text, string.c_str(UTF8));
    }
    ImGui::End();
}