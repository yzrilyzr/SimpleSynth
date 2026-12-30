#include "../SimpleSynthProject.h"
#include "../SimpleSynthWindow.h"
#include "interface/IMixer.h"
#include "Mixer.h"
#include "interface/IChannel.h"
#include "array/Array.hpp"
#include "dsp/RMSCompute.h"
#include "dsp/Limiter.h"
#include "dsp/FFT.h"
#include "implot.h"
using namespace yzrilyzr_simplesynth;
using namespace yzrilyzr_dsp;
using namespace yzrilyzr_array;
using namespace yzrilyzr_lang;

extern RingBufferSample fftRbfL;
extern std::mutex fftMutex;

void oscilloscopeWindow(CurrentProjectContext & ctx){
	IMixer & mixer=*ctx.mixer;
	ImGui::Begin(ctx.LANG.getc("window.oscilloscope.title"));
	static float * floatValues[2];
	static u_index length=0;
	static RMSCompute rmsL(2048), rmsR(2048);
	static int fsiz=8192;
	static FFT fft(fsiz);
	static SampleArray sarr(fsiz);
	static double * x_data=new double[fsiz];
	if(length == 0){
		length=mixer.getBufferSize();
		floatValues[0]=new float[length];
		floatValues[1]=new float[length];
	}
	u_sample * ch0=mixer.getOutput(0);
	u_sample * ch1=mixer.getOutput(1);
	for(u_index i=0;i < length;i++){
		floatValues[0][i]=(float)ch0[i];
		floatValues[1][i]=(float)ch1[i];
		rmsL.procDsp(ch0[i]);
		rmsR.procDsp(ch1[i]);
	}
	{
		std::unique_lock<std::mutex>(fftMutex);
		fft.inputRingBuffer(&fftRbfL, fsiz);
	}
	fft.fft();
	fft.outputMagnitude(sarr);
	for(u_index i=0;i < fsiz;i++){
		x_data[i]=(double)i * mixer.getSampleRate() / fsiz ;
	}
	//rmsL.procBlock(mixer.output[0], length);
	//rmsR.procBlock(mixer.output[1], length);
	ImGui::PlotLines(ctx.LANG.getc("window.oscilloscope.master_l"), floatValues[0], length, 0, "", -1.0f, 1.0f, ImVec2(500, 80.0f));
	ImGui::PlotLines(ctx.LANG.getc("window.oscilloscope.master_r"), floatValues[1], length, 0, "", -1.0f, 1.0f, ImVec2(500, 80.0f));
	if(ImPlot::BeginPlot(ctx.LANG.getc("window.oscilloscope.fft_l"), ImVec2(500, 160.0f), ImPlotFlags_NoTitle | ImPlotFlags_NoLegend)){
		ImPlot::SetupAxis(ImAxis_Y1, ctx.LANG.getc("window.eq.freq_response.magnitude"), ImPlotAxisFlags_Lock | ImPlotAxisFlags_NoLabel| ImPlotAxisFlags_AutoFit);
		ImPlot::SetupAxisLimits(ImAxis_Y1, 0, 0.12);
		ImPlot::SetupAxis(ImAxis_X1, ctx.LANG.getc("window.eq.freq_response.freq"), ImPlotAxisFlags_Lock | ImPlotAxisFlags_NoLabel);
		ImPlot::SetupAxisLimits(ImAxis_X1, 20, 21000);
		ImPlot::SetupAxisScale(ImAxis_X1, ImPlotScale_Log10);
		ImPlot::SetAxes(ImAxis_X1, ImAxis_Y1);
		DoubleArray da=Arrays::cast<double>(sarr);
		ImPlot::PlotLine(ctx.LANG.getc("window.eq.freq_response.magnitude"), x_data, da._array, fsiz);
		ImPlot::EndPlot();
	}
	ImGui::ProgressBar(rmsL.rms());
	ImGui::ProgressBar(rmsR.rms());
	if(ImGui::BeginTable("table1", 2)){
		for(auto & channel : mixer.getAllChannels()){
			u_sample * cch0=channel->getOutput(0);
			u_sample * cch1=channel->getOutput(1);
			for(u_index i=0;i < length;i++){
				floatValues[0][i]=(float)cch0[i];
				floatValues[1][i]=(float)cch1[i];
			}
			ImGui::TableNextColumn();
			ImGui::PlotLines((channel->getName() + " L").c_str(UTF8), floatValues[0], length, 0, "", -1.0f, 1.0f, ImVec2(200, 20.0f));
			ImGui::PlotLines((channel->getName() + " R").c_str(UTF8), floatValues[1], length, 0, "", -1.0f, 1.0f, ImVec2(200, 20.0f));
			ImGui::ProgressBar(((Limiter &)*((ChannelData &)(*channel)).limiter[0]).gain, ImVec2(-1, 5), nullptr);
			ImGui::ProgressBar(((Limiter &)*((ChannelData &)(*channel)).limiter[1]).gain, ImVec2(-1, 5), nullptr);
		}
		ImGui::EndTable();
	}

	ImGui::End();
}