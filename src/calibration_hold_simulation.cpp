
#include <cmath>
#include <cstdio>
#include <math.h>
#define _CalibrationFreezeSettleTimeMs                   300     // [ms] shortest hold after the calibration has finished
#define _CalibrationFreezeMaxSettleTimeMs                4000    // [ms] longest hold after the calibration has finished
#define _CalibrationFreezeStableFrames                   5       // number of new frames in a row that must look normal
#define _CalibrationFreezeToleranceMaxC                  1.0     // [deg C] largest change of the maximum temperature between two frames that still counts as stable
#define _CalibrationFreezeToleranceOtherC                0.5     // [deg C] the same for the minimum, center and average temperature
#define _CalibrationFreezeMinSpreadRatio                 0.8     // (maximum - minimum) must be at least this part of the value before the calibration (a closed shutter gives a flat image)
#define _CalibrationFreezeSpreadCheckMinC                3.0     // [deg C] the spread check is skipped when the scene before the calibration was flatter than this
namespace System { struct Environment { static int TickCount; }; }
int System::Environment::TickCount = 100000;
volatile bool CalibrationActiveFlag=false, CalibrationSettlingFlag=false, CalibrationReportPendingFlag=false, CalibrationReportTimedOutFlag=false;
volatile int CalibrationSettleStartTick=0, CalibrationReportHoldMs=0, CalibrationReportStableFrames=0;
bool IsCapturedFrameNewFlag=true, LiveViewRunStopFlag=true;
double MaximumTemperature=0, MinimumTemperature=0, CenterTemperature=0, AverageTemperature=0;
float TemperatureUnitScaleFactor=1.0f;
static void RMH_CalibrationFreeze_ProcessFrame() {

	// State of the check - only used by the video thread
	static double ReferenceSpread = 0.0;
	static double PreviousMax = 0.0, PreviousMin = 0.0, PreviousCenter = 0.0, PreviousAverage = 0.0;
	static bool HavePreviousFrame = false;
	static unsigned int StableFrames = 0;
	static int SeenSettleStartTick = 0;

	// Only a new frame counts: a repeated frame (the same data converted again) would always look perfectly stable
	bool NewFrame = (IsCapturedFrameNewFlag == true && LiveViewRunStopFlag == true);

	double Maximum = MaximumTemperature;
	double Minimum = MinimumTemperature;
	double Center = CenterTemperature;
	double Average = AverageTemperature;

	// No calibration and no settling: remember what a normal frame looks like (the last one before a calibration is the reference)
	if (CalibrationActiveFlag == false && CalibrationSettlingFlag == false) {

		if (NewFrame == true) { ReferenceSpread = Maximum - Minimum; }
		HavePreviousFrame = false;
		StableFrames = 0;
		return;

	}

	// The calibration is running - the shutter is closed or moving, nothing to judge yet
	if (CalibrationActiveFlag == true) {

		HavePreviousFrame = false;
		StableFrames = 0;
		return;

	}

	// Settling after a calibration. A new settle phase starts counting from zero
	int SettleStartTick = CalibrationSettleStartTick;
	if (SettleStartTick != SeenSettleStartTick) {

		SeenSettleStartTick = SettleStartTick;
		HavePreviousFrame = false;
		StableFrames = 0;

	}

	if (NewFrame == false) { return; }

	// Time since the calibration has finished (wrap-safe)
	int ElapsedMilliSec = (int)(System::Environment::TickCount - SettleStartTick);

	// The limits are in degrees Celsius; the temperatures here are in the selected temperature unit (a difference needs the scale factor only)
	double Scale = (double)TemperatureUnitScaleFactor;
	if (Scale <= 0.0) { Scale = 1.0; }

	// Is this frame close to the previous new frame?
	bool FrameIsStable = (HavePreviousFrame == true &&
		fabs(Maximum - PreviousMax) <= _CalibrationFreezeToleranceMaxC * Scale &&
		fabs(Minimum - PreviousMin) <= _CalibrationFreezeToleranceOtherC * Scale &&
		fabs(Center - PreviousCenter) <= _CalibrationFreezeToleranceOtherC * Scale &&
		fabs(Average - PreviousAverage) <= _CalibrationFreezeToleranceOtherC * Scale);

	// Does the frame still show the scene (not a flat image)? Not checked when the scene was flat before the calibration
	bool SpreadIsNormal = (ReferenceSpread < _CalibrationFreezeSpreadCheckMinC * Scale) || ((Maximum - Minimum) >= ReferenceSpread * _CalibrationFreezeMinSpreadRatio);

	PreviousMax = Maximum;
	PreviousMin = Minimum;
	PreviousCenter = Center;
	PreviousAverage = Average;
	HavePreviousFrame = true;

	if (FrameIsStable == true && SpreadIsNormal == true) { StableFrames++; }
	else { StableFrames = 0; }

	// End the hold: the frames look normal again (not before the shortest hold time), or the longest hold time has passed
	bool FramesLookNormal = (ElapsedMilliSec >= _CalibrationFreezeSettleTimeMs && StableFrames >= _CalibrationFreezeStableFrames);
	bool TimedOut = (ElapsedMilliSec >= _CalibrationFreezeMaxSettleTimeMs);

	if (FramesLookNormal == true || TimedOut == true) {

		CalibrationReportHoldMs = ElapsedMilliSec;
		CalibrationReportStableFrames = (int)StableFrames;
		CalibrationReportTimedOutFlag = (FramesLookNormal == false);
		CalibrationReportPendingFlag = true;

		CalibrationSettlingFlag = false;
		HavePreviousFrame = false;
		StableFrames = 0;

	}

}


// one frame every 40 ms
static void frame(double mx,double mn,double c,double av,bool isnew=true){
  MaximumTemperature=mx;MinimumTemperature=mn;CenterTemperature=c;AverageTemperature=av;IsCapturedFrameNewFlag=isnew;
  RMH_CalibrationFreeze_ProcessFrame(); System::Environment::TickCount+=40; }
static void start_cal(){ CalibrationActiveFlag=true; }
static void end_cal(){ CalibrationSettleStartTick=System::Environment::TickCount; CalibrationSettlingFlag=true; CalibrationActiveFlag=false; }
static void report(const char* n){ printf("%-44s settling=%d pending=%d hold=%4d ms stable=%d timeout=%d\n",n,(int)CalibrationSettlingFlag,(int)CalibrationReportPendingFlag,CalibrationReportHoldMs,CalibrationReportStableFrames,(int)CalibrationReportTimedOutFlag); CalibrationReportPendingFlag=false; }
static void normal(int n,double sc=1.0){ for(int i=0;i<n;i++) frame(47+0.1*(i%3),20.3,28,30); }
int main(){
  // 1 clean calibration: closed shutter plateau (flat), then normal frames
  normal(20); start_cal(); for(int i=0;i<35;i++) frame(29,27.5,28.2,28.2); end_cal();
  for(int i=0;i<4;i++) frame(29,27.5,28.2,28.2);        // shutter still closed 160 ms after the app thinks it is done
  normal(12); report("1 flat frames then normal");
  // 2 transition frames (like the spikes): max low, min/center high, then settling
  normal(20); start_cal(); for(int i=0;i<35;i++) frame(29,27.5,28.2,28.2); end_cal();
  frame(43.5,21.8,29.5,31);frame(44.5,21.4,29.0,30.5);frame(46,20.8,28.4,30.2);frame(46.9,20.4,28.1,30.0); normal(12); report("2 transition frames after the calibration");
  // 3 frames never look normal -> time limit
  normal(20); start_cal(); end_cal(); for(int i=0;i<120;i++) frame(29+ (i%2)*3,27.5,28.2,28.2); report("3 never normal (timeout)");
  // 4 repeated frames (no new frame) must not count
  normal(20); start_cal(); end_cal(); for(int i=0;i<60;i++) frame(47,20.3,28,30,false); report("4 repeated frames only (no progress)");
  for(int i=0;i<110;i++) frame(47,20.3,28,30,false); // time passes
  frame(47,20.3,28,30,true); report("4b first new frame after the time limit");
  // 5 flat scene before the calibration (spread < 3 C): spread check skipped
  for(int i=0;i<20;i++) frame(25.5,24.8,25.1,25.1); start_cal(); end_cal(); for(int i=0;i<20;i++) frame(25.5,24.8,25.1,25.1); report("5 flat scene (spread check skipped)");
  // 6 Fahrenheit: scale 1.8, same physical scene
  TemperatureUnitScaleFactor=1.8f;
  for(int i=0;i<20;i++) frame(1.8*47+32,1.8*20.3+32,1.8*28+32,1.8*30+32); start_cal(); end_cal();
  for(int i=0;i<20;i++) frame(1.8*47+32+0.1*(i%3),1.8*20.3+32,1.8*28+32,1.8*30+32); report("6 Fahrenheit, normal frames");
  // 7 real fast change after calibration (camera moved): bounded by the limit
  TemperatureUnitScaleFactor=1.0f;
  normal(20); start_cal(); end_cal(); for(int i=0;i<150;i++) frame(60-0.2*i,21,30,33); report("7 smooth slow change (not a transition)");
  // 8 an odd frame in the middle of the settling restarts the count
  normal(20); start_cal(); for(int i=0;i<35;i++) frame(29,27.5,28.2,28.2); end_cal();
  for(int i=0;i<8;i++) frame(47,20.3,28,30); frame(43.0,21.9,29.6,31.0); for(int i=0;i<10;i++) frame(47,20.3,28,30); report("8 odd frame at 8 frames, count restarts");
  // 9 abrupt jump of the scene (camera moved fast) during the settling
  normal(20); start_cal(); end_cal(); for(int i=0;i<10;i++) frame(47,20.3,28,30); for(int i=0;i<30;i++) frame(70,25,40,45); report("9 scene jumps once, then steady");
  return 0; }
