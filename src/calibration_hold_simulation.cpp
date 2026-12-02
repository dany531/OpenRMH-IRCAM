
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
volatile int CalibrationSettleStartTick=0, CalibrationReportHoldMs=0, CalibrationReportStableFrames=0, CalibrationReportFramesChecked=0, CalibrationReportFramesNotStable=0, CalibrationReportFramesFlat=0, CalibrationReportLongestGapMs=0;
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

	// Numbers that explain a long hold (only counted while settling)
	static int FramesChecked = 0, FramesNotStable = 0, FramesFlat = 0;
	static int LastFrameTick = 0, LongestGapMs = 0;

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
		FramesChecked = 0;
		FramesNotStable = 0;
		FramesFlat = 0;
		LastFrameTick = SettleStartTick;
		LongestGapMs = 0;

	}

	if (NewFrame == false) { return; }

	// Time since the calibration has finished (wrap-safe), and the time since the previous frame was checked (for the first frame: since the calibration finished)
	int NowTick = System::Environment::TickCount;
	int ElapsedMilliSec = (int)(NowTick - SettleStartTick);
	int GapMilliSec = (int)(NowTick - LastFrameTick);
	if (GapMilliSec > LongestGapMs) { LongestGapMs = GapMilliSec; }
	LastFrameTick = NowTick;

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

	FramesChecked++;
	if (HavePreviousFrame == true && FrameIsStable == false) { FramesNotStable++; }
	if (SpreadIsNormal == false) { FramesFlat++; }

	PreviousMax = Maximum;
	PreviousMin = Minimum;
	PreviousCenter = Center;
	PreviousAverage = Average;
	HavePreviousFrame = true;

	if (FrameIsStable == true && SpreadIsNormal == true) { StableFrames++; }
	else { StableFrames = 0; }

	// End the hold: the frames look normal again (not before the shortest hold time), or the longest hold time has passed.
	// After the longest hold time the values are already released by RMH_IsCalibrationFreezeActive, so a check that only gets there later (slow video
	// processing) is reported as the time limit, even when the frames look normal by then.
	bool TimedOut = (ElapsedMilliSec >= _CalibrationFreezeMaxSettleTimeMs);
	bool FramesLookNormal = (TimedOut == false && ElapsedMilliSec >= _CalibrationFreezeSettleTimeMs && StableFrames >= _CalibrationFreezeStableFrames);

	if (FramesLookNormal == true || TimedOut == true) {

		CalibrationReportHoldMs = ElapsedMilliSec;
		CalibrationReportStableFrames = (int)StableFrames;
		CalibrationReportTimedOutFlag = TimedOut;
		CalibrationReportFramesChecked = FramesChecked;
		CalibrationReportFramesNotStable = FramesNotStable;
		CalibrationReportFramesFlat = FramesFlat;
		CalibrationReportLongestGapMs = LongestGapMs;
		CalibrationReportPendingFlag = true;

		CalibrationSettlingFlag = false;
		HavePreviousFrame = false;
		StableFrames = 0;

	}

}


static void frame(double mx,double mn,double c,double av,int dt=40){
  System::Environment::TickCount+=dt; MaximumTemperature=mx;MinimumTemperature=mn;CenterTemperature=c;AverageTemperature=av;IsCapturedFrameNewFlag=true;
  RMH_CalibrationFreeze_ProcessFrame(); }
static void start_cal(){ CalibrationActiveFlag=true; }
static void end_cal(){ CalibrationSettleStartTick=System::Environment::TickCount; CalibrationSettlingFlag=true; CalibrationActiveFlag=false; }
static void report(const char* n){ printf("%-46s pending=%d hold=%5d ms timeout=%d stable=%d checked=%d notstable=%d flat=%d gap=%d\n",n,(int)CalibrationReportPendingFlag,CalibrationReportHoldMs,(int)CalibrationReportTimedOutFlag,CalibrationReportStableFrames,CalibrationReportFramesChecked,CalibrationReportFramesNotStable,CalibrationReportFramesFlat,CalibrationReportLongestGapMs); CalibrationReportPendingFlag=false; }
static void normal(int n){ for(int i=0;i<n;i++) frame(47+0.1*(i%3),20.3,28,30); }
int main(){
  normal(20); start_cal(); for(int i=0;i<35;i++) frame(29,27.5,28.2,28.2); end_cal(); for(int i=0;i<4;i++) frame(29,27.5,28.2,28.2); normal(12); report("1 shutter still closed 4 frames, then normal");
  normal(20); start_cal(); end_cal(); normal(12); report("2 all normal at once");
  // video thread stalls: 3 normal frames, then nothing for 2.3 s, then normal frames (UI thread busy)
  normal(20); start_cal(); end_cal(); frame(47,20.3,28,30); frame(47,20.3,28,30); frame(47,20.3,28,30); frame(47,20.3,28,30,6000); frame(47,20.3,28,30); report("3 video thread stalls 6 s");
  // slow video processing: a frame every 400 ms (UI very busy)
  normal(20); start_cal(); end_cal(); for(int i=0;i<12;i++) frame(47,20.3,28,30,400); report("4 one frame every 400 ms");
  // first frame only after 5 s
  normal(20); start_cal(); end_cal(); frame(47,20.3,28,30,5000); report("5 first frame 5 s after the calibration");
  return 0; }
