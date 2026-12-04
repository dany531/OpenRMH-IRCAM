/*
 *  RMH_Application_ThermalViewer.c
 *
 *  Author: Rune Mark Hansen
 *  Date: april 2023
 *
 */

// Included libraries
#include <limits>
#include <math.h>
#include "RMH_Application_ThermalViewer.h"
#include "RMH_MathConversions_Library.h"
#include "RMH_ImageProcessing_Library.h"
#include "RMH_ThermalCameraSupport_Library.h"
#include "RMH_AnalysisMode_Routines.h"
#include "RMH_OpenGL_Winforms.h"
#include "VideoPlayBackTools.h"
#include "CrashRecoveryDialog.h"
#include <windows.h>						// SetThreadExecutionState (keeps the PC awake while a data logging session runs)

// Included resources
#include "GlobalObjectsAndVariables.h"
#include "RMH_SupportedIRCameras_Resources.h"
#include "RMH_2DPlotDataSetSources_Resources.h"
#include "RMH_EmissivityTable_Resources.h"
#include "RMH_TemperatureAlarms_Resources.h"
#include "RMH_FullFrameTempData_Resources.h"
#include "RMH_DataLoggingFeature_Resources.h"
#include "RMH_GeneralTriggerEvent_Resources.h"
#include "RMH_Application_ColorBarAndPalette.h"

// Global namespaces
using namespace System;
using namespace System::Windows::Forms;
using namespace System::Threading;
using namespace std;

// Static formatted color palette arrays
static unsigned short FormattedLiveViewPalette[3][16384];
static unsigned short FormattedDualLiveViewPalette[3][16384];

// ROI enable flag and render order arrays
static unsigned short ActiveROIRenderingOrder[_MaxNumberOfMovableRectangles] = { 0,0,0,0,0,0,0,0,0,0 };
static bool ActiveROIEnableFlags[_MaxNumberOfMovableRectangles] = { false,false,false,false,false,false,false,false,false,false };

// Temp measurement enable flag and render order arrays
static unsigned short ActiveTempMeasRenderingOrder[_MaxNumberOfMovableCrosshairs] = { 0,0,0,0,0,0,0,0,0,0 };
static bool ActiveTempMeasEnableFlags[_MaxNumberOfMovableCrosshairs] = { false,false,false,false,false,false,false,false,false,false };

// Temp measurement enable flag and render order arrays
static unsigned short ActiveTempLineRenderingOrder[_MaxNumberOfMovableLines] = { 0,0,0,0,0 };
static bool ActiveTempLineEnableFlags[_MaxNumberOfMovableLines] = { false,false,false,false,false };

// ----------------- Application Feature Enable Handling Routines ------------------ //

void RMH_Application_DisableMainGUIMenuButtons() {

	// This routine enables or disables a given application feature set.

	// Loop through the whole array of menu buttons
	for (unsigned int i = 0; i < GlobalVariables::MainGUILeftMenuButtons->Length; i++) {

		// Disable the main menu feature buttons
		GlobalVariables::MainGUILeftMenuButtons[i]->Enabled = false;

	}

}

void RMH_Application_EnableApplicationFeatures() {

	// This routine enables application features depending on whether the application is in trial or full feature mode

	// Enable the associated application feature set
	// Was a camera connected correctly, or is Recording/Snapshot Analysis mode selected
	if (IRCamera.ConnectedFlag == true || GlobalVariables::GlobalCameraSourceDropList->SelectedIndex == _SnapShotAnalysisMode || GlobalVariables::GlobalCameraSourceDropList->SelectedIndex == _RecordingAnalysisMode) {

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Genuine License Check Successful!", _StatusMessageType_Success);

		// Feature set enabled for the associated feature mode
		GlobalVariables::GlobalCursorTempTrackButton->Enabled = true;
		GlobalVariables::GlobalAddTempMeasButton->Enabled = true;
		GlobalVariables::GlobalAddROIMeasButton->Enabled = true;
		GlobalVariables::GlobalAddTempSpecLineButton->Enabled = true;
		GlobalVariables::GlobalShowLineHistButton->Enabled = true;
		GlobalVariables::GlobalImageSharpButton->Enabled = true;
		GlobalVariables::GlobalCalibrateCameraButton->Enabled = true;
		GlobalVariables::GlobalTempRangeButton->Enabled = true;
		GlobalVariables::GlobalFixedAspectRatioButton->Enabled = true;
		GlobalVariables::GlobalRecordingButton->Enabled = true;
		GlobalVariables::GlobalUltraResolutionButton->Enabled = true;
		GlobalVariables::GlobalPeriodicTimerTriggerButton->Enabled = true;
		GlobalVariables::GlobalEnhancedResButton->Enabled = true;

		// Enable the dual color palette ComboBox
		GlobalVariables::GlobalDualColorPaletteComboBox->Enabled = true;

		// Enable the save full-frame temperature data feature
		GlobalVariables::GlobalSaveTempFrameDataButton->Enabled = true;

		// Enable the snapshot feature
		GlobalVariables::GlobalSnapshotButton->Enabled = true;

		// Enable the live view dual color palette feature
		GlobalVariables::GlobalDualColorPaletteButton->Enabled = true;

		// Enable various camera configuration menu features
		GlobalVariables::GlobalAutoCalMenuButton->Enabled = true;
		GlobalVariables::GlobalSnapshotConfigMenuButton->Enabled = true;
		GlobalVariables::GlobalVideoRecordingMenuButton->Enabled = true;
		GlobalVariables::GlobalTempPlotDataSetSettingsMenuButton->Enabled = true;
		GlobalVariables::GlobalDataLoggingSettingsMenuButton->Enabled = true;
		GlobalVariables::GlobalTempAlarmsConfigMenuButton->Enabled = true;
		GlobalVariables::GlobalPeriodicTriggerConfigMenuButton->Enabled = true;

		// Enable the live view stream context menu features
		GlobalVariables::GlobalLiveViewMWRotationStripMenuItem->Enabled = true;
		GlobalVariables::GlobalRotateLiveViewCWStripMenuItem->Enabled = true;
		GlobalVariables::GlobalRotateLiveViewCCWStripMenuItem->Enabled = true;
		GlobalVariables::GlobalSetSharpStdDivToolStripMenuItem->Enabled = true;
		GlobalVariables::GlobalimageSharpeningStrengthToolStripMenuItem->Enabled = true;
		GlobalVariables::GlobalshowUnsharpMaskToolStripMenuItem->Enabled = true;
		GlobalVariables::GlobaldeleteLineToolStripMenuItem->Enabled = true;
		GlobalVariables::GlobaldeleteROIToolStripMenuItem->Enabled = true;
		GlobalVariables::GlobaldeleteTempLabelToolStripMenuItem->Enabled = true;
		GlobalVariables::GlobaldeleteAllToolStripMenuItem2->Enabled = true;
		GlobalVariables::GlobalchangeLineColorsToolStripMenuItem->Enabled = true;
		GlobalVariables::GlobalchangeROIColorsToolStripMenuItem->Enabled = true;
		GlobalVariables::GlobalLiveViewSplitViewToolStripMenuItem->Enabled = true;

		// Enable the live view colorbar context menu features
		GlobalVariables::GlobaltemperatureRangeToolStripMenuItem->Enabled = true;
		GlobalVariables::GlobalenableFullPaletteRangeAdjustmentToolStripMenuItem->Enabled = true;
		GlobalVariables::GlobaladjustDualPaletteRangeToolStripMenuItem->Enabled = true;

		// Loop through the whole array of menu buttons
		for (unsigned int i = 0; i < GlobalVariables::MainGUILeftMenuButtons->Length; i++) {

			// Enable the main menu feature buttons
			GlobalVariables::MainGUILeftMenuButtons[i]->Enabled = true;

		}

	}

}

// ----------------------- Camera Configuration Handling Routines ----------------------- //

void RMH_ThermalViewer_EnableCameraConfigurationControls(bool EnableState) {

	// This routine enables or disables the camera configuration GUI components

	// Enable the camera configuration NumericUpDowns
	for (unsigned int i = 0; i < (unsigned int)GlobalVariables::CameraConfigNumericUpDowns->Length; i++) {

		// Enable the camera configuration NumericUpDowns
		GlobalVariables::CameraConfigNumericUpDowns[i]->Enabled = EnableState;

	}

	// Enable the Read/Set/Recover camera configuration buttons
	GlobalVariables::GlobalReadCameraConfigButton->Enabled = EnableState;
	GlobalVariables::GlobalSetCameraConfigButton->Enabled = EnableState;
	GlobalVariables::GlobalRecoverDefaultCameraSettingsButton->Enabled = EnableState;

}

void RMH_ThermalViewer_ReadAndDisplayCameraConfigParameters() {

	// This routine reads and shows the internal camera configuration parameters read

	// Local variables
	bool ConfigurationValuesOKFlag[6] = { false, false, false, false, false, false };

	// Check whether a camera is connected
	if (IRCamera.ConnectedFlag == true) {

		// Read a single data frame from the thermal camera
		RMH_IRThermalCamera_ReadFrameRaw(&IRCameraFrameData[0], &VideoFrameSize);
		// Format the raw YUY2 data to a 16-bit thermal data array
		RMH_IRThermalCamera_ConvertYUY2To14BitThermalDataArray(&IRCamera, &IRCameraFrameData[0], &FrameThermalDataRaw[0]);
		// Read the frame metadata of the IR camera and calculate the internal IR sensor temperatures
		RMH_IRThermalCamera_ReadCalFrameMetaData(&FrameThermalDataRaw[0], &IRCamera, IRCamera.ThermalCameraSupportPool);

		// Read the internal configuration parameters of the camera
		RMH_IRThermalCamera_ReadCameraConfigParameters(&FrameThermalDataRaw[0], &IRCamera, IRCamera.ThermalCameraSupportPool);

		// Write the internal camera configuration parameters read to the camera configuration panel
		//RMH_Winforms_NumericUpDown_ChangeNumber(NumericUpDowns[0], IRCamera.TemperatureCorrectionSetting, TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor); - Not used
		ConfigurationValuesOKFlag[1] = RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[1], IRCamera.AmbientTemperatureSetting, TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, _IRThermalCameraDefault_AmbientTemperatureValue);
		ConfigurationValuesOKFlag[2] = RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[2], IRCamera.ReflectedTemperatureSetting, TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, _IRThermalCameraDefault_ReflectedTemperatureValue);
		ConfigurationValuesOKFlag[3] = RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[3], IRCamera.HumiditySetting, 1, 0, _IRThermalCameraDefault_SurroundingHumidityValue);
		ConfigurationValuesOKFlag[4] = RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[4], IRCamera.EmissivitySetting, 1, 0, _IRThermalCameraDefault_ObjectEmissivityValue);
		ConfigurationValuesOKFlag[5] = RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[5], IRCamera.DistanceSetting, 1, 0, _IRThermalCameraDefault_ObjectDistanceValue);

		// Check whether the configuration values were out of range
		if (ConfigurationValuesOKFlag[1] == false) {

			// Write GUI status message
			RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Reflected Temperature Setting Was Out Of Range - Using Default Value.", _StatusMessageType_Error);
			// Update the associated configuration value to the default value
			IRCamera.ReflectedTemperatureSetting = _IRThermalCameraDefault_ReflectedTemperatureValue;

		}
		if (ConfigurationValuesOKFlag[2] == false) {

			// Write GUI status message
			RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Ambient Temperature Setting Was Out Of Range - Using Default Value.", _StatusMessageType_Error);
			// Update the associated configuration value to the default value
			IRCamera.AmbientTemperatureSetting = _IRThermalCameraDefault_AmbientTemperatureValue;

		}
		if (ConfigurationValuesOKFlag[3] == false) {

			// Write GUI status message
			RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Humidity Setting Was Out Of Range - Using Default Value.", _StatusMessageType_Error);
			// Update the associated configuration value to the default value
			IRCamera.HumiditySetting = _IRThermalCameraDefault_SurroundingHumidityValue;

		}
		if (ConfigurationValuesOKFlag[4] == false) {

			// Write GUI status message
			RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Emissivity Setting Was Out Of Range - Using Default Value.", _StatusMessageType_Error);
			// Update the associated configuration value to the default value
			IRCamera.EmissivitySetting = _IRThermalCameraDefault_ObjectEmissivityValue;

		}
		if (ConfigurationValuesOKFlag[5] == false) {

			// Write GUI status message
			RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Distance Setting Was Out Of Range - Using Default Value.", _StatusMessageType_Error);
			// Update the associated configuration value to the default value
			IRCamera.DistanceSetting = _IRThermalCameraDefault_ObjectDistanceValue;

		}

		// Write GUI start message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "The Thermal Camera Configuration Has Been Read And Displayed.", _StatusMessageType_Success);

	}
	else {

		// Write GUI start message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Please Connect To A Thermal Camera Before Reading The Configuration!", _StatusMessageType_Normal);

	}

}

void RMH_ThermalViewer_ReadAndDisplayRAWVideoFileCameraConfigParameters() {

	// This routine reads and shows the internal camera configuration parameters read
	// These are for the video RAW file read in "Recording Analysis" mode

	// Write the internal camera configuration parameters read to the camera configuration panel
	RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[0], IRCamera.TemperatureCorrectionSetting, 1, 0, _IRThermalCameraDefault_TemperatureCorrectionValue);
	RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[1], IRCamera.AmbientTemperatureSetting, TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, _IRThermalCameraDefault_AmbientTemperatureValue);
	RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[2], IRCamera.ReflectedTemperatureSetting, TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, _IRThermalCameraDefault_ReflectedTemperatureValue);
	RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[3], IRCamera.HumiditySetting, 1, 0, _IRThermalCameraDefault_SurroundingHumidityValue);
	RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[4], IRCamera.EmissivitySetting, 1, 0, _IRThermalCameraDefault_ObjectEmissivityValue);
	RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[5], IRCamera.DistanceSetting, 1, 0, _IRThermalCameraDefault_ObjectDistanceValue);

	// Write GUI start message
	RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "The Thermal Camera Configuration Has Been Read From The Video File And Displayed In The Settings Menu", _StatusMessageType_Success);

}

void RMH_ThermalViewer_ReadAndDisplayRAWSnapShotFileCameraConfigParameters() {

	// This routine reads and shows the internal camera configuration parameters read
	// These are for the snapshot RAW file read in "Snapshot Analysis" mode

	// Write the internal camera configuration parameters read to the camera configuration panel
	RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[0], IRCamera.TemperatureCorrectionSetting, 1, 0, _IRThermalCameraDefault_TemperatureCorrectionValue);
	RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[1], IRCamera.AmbientTemperatureSetting, TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, _IRThermalCameraDefault_AmbientTemperatureValue);
	RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[2], IRCamera.ReflectedTemperatureSetting, TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, _IRThermalCameraDefault_ReflectedTemperatureValue);
	RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[3], IRCamera.HumiditySetting, 1, 0, _IRThermalCameraDefault_SurroundingHumidityValue);
	RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[4], IRCamera.EmissivitySetting, 1, 0, _IRThermalCameraDefault_ObjectEmissivityValue);
	RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[5], IRCamera.DistanceSetting, 1, 0, _IRThermalCameraDefault_ObjectDistanceValue);

	// Write GUI start message
	RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "The Thermal Camera Configuration Has Been Read From The SnapShot File And Displayed In The Settings Menu", _StatusMessageType_Success);

}

void RMH_ThermalViewer_SetCameraConfigParameters() {

	// This routine writes the configured configuration parameters to the camera

	// Check and compensate for the temperature unit setting
	switch (TempUnitState) {

		// Temperature unit: Celsius
		case 1:

			// Convert back to Celsius and update the camera configuration parameter
			IRCamera.AmbientTemperatureSetting = RMH_Conversion_SystemDecimalToFloat(GlobalVariables::CameraConfigNumericUpDowns[1]->Value);
			IRCamera.ReflectedTemperatureSetting = RMH_Conversion_SystemDecimalToFloat(GlobalVariables::CameraConfigNumericUpDowns[2]->Value);

		break;

		// Temperature unit: Fahrenheit
		case 2:

			// Convert back to Celsius and update the camera configuration parameter
			IRCamera.AmbientTemperatureSetting = 0.55556f * (RMH_Conversion_SystemDecimalToFloat(GlobalVariables::CameraConfigNumericUpDowns[1]->Value) - 32.0f);
			IRCamera.ReflectedTemperatureSetting = 0.55556f * (RMH_Conversion_SystemDecimalToFloat(GlobalVariables::CameraConfigNumericUpDowns[2]->Value) - 32.0f);

		break;

		// Temperature unit: Kelvin
		case 3:

			// Convert back to Celsius and update the camera configuration parameter
			IRCamera.AmbientTemperatureSetting = RMH_Conversion_SystemDecimalToFloat(GlobalVariables::CameraConfigNumericUpDowns[1]->Value) - 273.15f;
			IRCamera.ReflectedTemperatureSetting = RMH_Conversion_SystemDecimalToFloat(GlobalVariables::CameraConfigNumericUpDowns[2]->Value) - 273.15f;

		break;

	}

	// Update the camera configuration parameter in the "IRCamera" object from the associated GUI NumericUpDowns
	IRCamera.TemperatureCorrectionSetting = RMH_Conversion_SystemDecimalToFloat(GlobalVariables::CameraConfigNumericUpDowns[0]->Value);
	IRCamera.HumiditySetting = RMH_Conversion_SystemDecimalToFloat(GlobalVariables::CameraConfigNumericUpDowns[3]->Value);
	IRCamera.EmissivitySetting = RMH_Conversion_SystemDecimalToFloat(GlobalVariables::CameraConfigNumericUpDowns[4]->Value);
	IRCamera.DistanceSetting = RMH_Conversion_SystemDecimalToFloat(GlobalVariables::CameraConfigNumericUpDowns[5]->Value);

	// Write the configured camera configuration parameters from the "IRcamera" object to the internal memory of the camera.
	RMH_IRThermalCamera_SaveConfigParametersToCamera(&IRCamera, IRCamera.ThermalCameraSupportPool);

	// Write GUI start message
	RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "New Thermal Camera Configuration Has Been Set.", _StatusMessageType_Success);

	// Generate/update the temperature look-up table
	RMH_IRThermalCamera_GenerateThermoGrapicLookUpTable(&IRCamera, IRCamera.ThermalCameraSupportPool);

}

void RMH_ThermalViewer_SetCameraConfigUpDownRanges(float TemperatureUnitScaleFactor, float TemperatureUnitOffsetFactor) {

	// This routine sets the maximum and minimum ranges of the NumericUpDowns of the camera configuration panel
	// as a result of a change of the temperature unit setting.

	// Configure the temperature correction max/min NumericUpDown limits
	GlobalVariables::CameraConfigNumericUpDowns[0]->Maximum = RMH_Conversion_FloatToSystemDecimal(_TempCorrectionUpDown_DefaultMaxValue);
	GlobalVariables::CameraConfigNumericUpDowns[0]->Minimum = RMH_Conversion_FloatToSystemDecimal(_TempCorrectionUpDown_DefaultMinValue);

	// Configure the ambient temperature max/min NumericUpDown limits
	GlobalVariables::CameraConfigNumericUpDowns[1]->Maximum = RMH_Conversion_FloatToSystemDecimal((_AmbientTempUpDown_DefaultMaxValue * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor);
	GlobalVariables::CameraConfigNumericUpDowns[1]->Minimum = RMH_Conversion_FloatToSystemDecimal((_AmbientTempUpDown_DefaultMinValue * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor);

	// Configure the reflected temperature max/min NumericUpDown limits
	GlobalVariables::CameraConfigNumericUpDowns[2]->Maximum = RMH_Conversion_FloatToSystemDecimal((_ReflectedTempUpDown_DefaultMaxValue * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor);
	GlobalVariables::CameraConfigNumericUpDowns[2]->Minimum = RMH_Conversion_FloatToSystemDecimal((_ReflectedTempUpDown_DefaultMinValue * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor);

}

void RMH_ThermalViewer_RecoverDefaultCameraTempConfiguration() {

	// This routine sets the default temperature configuration for the connected thermal camera

	// Set/write the default temperature configuration values to the associated UpDowns 
	GlobalVariables::CameraConfigNumericUpDowns[0]->Value = (System::Decimal)_IRThermalCameraDefault_TemperatureCorrectionValue;                                                                // Temperature correction
	GlobalVariables::CameraConfigNumericUpDowns[1]->Value = (System::Decimal)((_IRThermalCameraDefault_AmbientTemperatureValue * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor);    // Ambient temperature
	GlobalVariables::CameraConfigNumericUpDowns[2]->Value = (System::Decimal)((_IRThermalCameraDefault_ReflectedTemperatureValue * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor);  // Reflected temperature
	GlobalVariables::CameraConfigNumericUpDowns[3]->Value = (System::Decimal)_IRThermalCameraDefault_SurroundingHumidityValue;                                                                  // Humidity 
	GlobalVariables::CameraConfigNumericUpDowns[4]->Value = (System::Decimal)_IRThermalCameraDefault_ObjectEmissivityValue;                                                                     // Emissivity
	GlobalVariables::CameraConfigNumericUpDowns[5]->Value = (System::Decimal)_IRThermalCameraDefault_ObjectDistanceValue;                                                                       // Distance

}

// ---------------- 2D Temperature Plot Handling & Configuration Routines ---------------- //

void RMH_ThermalViewer_Set2DPlotDataSetSource(double **Plot2DDataSetSourcePointer, unsigned char DataSource) {

	// This routine sets the data set pointers of the 2D plot to the selected data source

	// Which data source is selected
	switch (DataSource) {

		// Set the data source pointer
		case _2DPlotDataSource_MaximumTemp:			*Plot2DDataSetSourcePointer = &MaximumTemperature;				break;
		case _2DPlotDataSource_MinimumTemp:			*Plot2DDataSetSourcePointer = &MinimumTemperature;				break;
		case _2DPlotDataSource_AverageTemp:			*Plot2DDataSetSourcePointer = &AverageTemperature;				break;
		case _2DPlotDataSource_CenterTemp:			*Plot2DDataSetSourcePointer = &CenterTemperature;				break;
		case _2DPlotDataSource_TempPoint1:			*Plot2DDataSetSourcePointer = &TempMeasurementValues[0];		break;
		case _2DPlotDataSource_TempPoint2:			*Plot2DDataSetSourcePointer = &TempMeasurementValues[1];		break;
		case _2DPlotDataSource_TempPoint3:			*Plot2DDataSetSourcePointer = &TempMeasurementValues[2];		break;
		case _2DPlotDataSource_TempPoint4:			*Plot2DDataSetSourcePointer = &TempMeasurementValues[3];		break;
		case _2DPlotDataSource_TempPoint5:			*Plot2DDataSetSourcePointer = &TempMeasurementValues[4];		break;
		case _2DPlotDataSource_TempPoint6:			*Plot2DDataSetSourcePointer = &TempMeasurementValues[5];		break;
		case _2DPlotDataSource_TempPoint7:			*Plot2DDataSetSourcePointer = &TempMeasurementValues[6];		break;
		case _2DPlotDataSource_TempPoint8:			*Plot2DDataSetSourcePointer = &TempMeasurementValues[7];		break;
		case _2DPlotDataSource_TempPoint9:			*Plot2DDataSetSourcePointer = &TempMeasurementValues[8];		break;
		case _2DPlotDataSource_TempPoint10:			*Plot2DDataSetSourcePointer = &TempMeasurementValues[9];		break;
		case _2DPlotDataSource_Line1MaxTemp:		*Plot2DDataSetSourcePointer = &TempLinesMaxTempValues[0];		break;
		case _2DPlotDataSource_Line1MinTemp:		*Plot2DDataSetSourcePointer = &TempLinesMinTempValues[0];		break;
		case _2DPlotDataSource_Line1AvgTemp:		*Plot2DDataSetSourcePointer = &TempLinesAvgTempValues[0];		break;
		case _2DPlotDataSource_Line2MaxTemp:		*Plot2DDataSetSourcePointer = &TempLinesMaxTempValues[1];		break;
		case _2DPlotDataSource_Line2MinTemp:		*Plot2DDataSetSourcePointer = &TempLinesMinTempValues[1];		break;
		case _2DPlotDataSource_Line2AvgTemp:		*Plot2DDataSetSourcePointer = &TempLinesAvgTempValues[1];		break;
		case _2DPlotDataSource_Line3MaxTemp:		*Plot2DDataSetSourcePointer = &TempLinesMaxTempValues[2];		break;
		case _2DPlotDataSource_Line3MinTemp:		*Plot2DDataSetSourcePointer = &TempLinesMinTempValues[2];		break;
		case _2DPlotDataSource_Line3AvgTemp:		*Plot2DDataSetSourcePointer = &TempLinesAvgTempValues[2];		break;
		case _2DPlotDataSource_Line4MaxTemp:		*Plot2DDataSetSourcePointer = &TempLinesMaxTempValues[3];		break;
		case _2DPlotDataSource_Line4MinTemp:		*Plot2DDataSetSourcePointer = &TempLinesMinTempValues[3];		break;
		case _2DPlotDataSource_Line4AvgTemp:		*Plot2DDataSetSourcePointer = &TempLinesAvgTempValues[3];		break;
		case _2DPlotDataSource_Line5MaxTemp:		*Plot2DDataSetSourcePointer = &TempLinesMaxTempValues[4];		break;
		case _2DPlotDataSource_Line5MinTemp:		*Plot2DDataSetSourcePointer = &TempLinesMinTempValues[4];		break;
		case _2DPlotDataSource_Line5AvgTemp:		*Plot2DDataSetSourcePointer = &TempLinesAvgTempValues[4];		break;
		case _2DPlotDataSource_ROI1MaxTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[0].MaxValue;	break;
		case _2DPlotDataSource_ROI1MinTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[0].MinValue;	break;
		case _2DPlotDataSource_ROI1AvgTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[0].AvgValue;	break;
		case _2DPlotDataSource_ROI2MaxTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[1].MaxValue;	break;
		case _2DPlotDataSource_ROI2MinTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[1].MinValue;	break;
		case _2DPlotDataSource_ROI2AvgTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[1].AvgValue;	break;
		case _2DPlotDataSource_ROI3MaxTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[2].MaxValue;	break;
		case _2DPlotDataSource_ROI3MinTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[2].MinValue;	break;
		case _2DPlotDataSource_ROI3AvgTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[2].AvgValue;	break;
		case _2DPlotDataSource_ROI4MaxTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[3].MaxValue;	break;
		case _2DPlotDataSource_ROI4MinTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[3].MinValue;	break;
		case _2DPlotDataSource_ROI4AvgTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[3].AvgValue;	break;
		case _2DPlotDataSource_ROI5MaxTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[4].MaxValue;	break;
		case _2DPlotDataSource_ROI5MinTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[4].MinValue;	break;
		case _2DPlotDataSource_ROI5AvgTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[4].AvgValue;	break;
		case _2DPlotDataSource_ROI6MaxTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[5].MaxValue;	break;
		case _2DPlotDataSource_ROI6MinTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[5].MinValue;	break;
		case _2DPlotDataSource_ROI6AvgTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[5].AvgValue;	break;
		case _2DPlotDataSource_ROI7MaxTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[6].MaxValue;	break;
		case _2DPlotDataSource_ROI7MinTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[6].MinValue;	break;
		case _2DPlotDataSource_ROI7AvgTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[6].AvgValue;	break;
		case _2DPlotDataSource_ROI8MaxTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[7].MaxValue;	break;
		case _2DPlotDataSource_ROI8MinTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[7].MinValue;	break;
		case _2DPlotDataSource_ROI8AvgTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[7].AvgValue;	break;
		case _2DPlotDataSource_ROI9MaxTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[8].MaxValue;	break;
		case _2DPlotDataSource_ROI9MinTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[8].MinValue;	break;
		case _2DPlotDataSource_ROI9AvgTemp:			*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[8].AvgValue;	break;
		case _2DPlotDataSource_ROI10MaxTemp:		*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[9].MaxValue;	break;
		case _2DPlotDataSource_ROI10MinTemp:		*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[9].MinValue;	break;
		case _2DPlotDataSource_ROI10AvgTemp:		*Plot2DDataSetSourcePointer = &ROIAreaPixelValues[9].AvgValue;	break;
		case _2DPlotDataSource_MousePositionTemp:   *Plot2DDataSetSourcePointer = &CursorTemperature;				break;
		case _2DPlotDataSource_ThermalSensorDrift:  *Plot2DDataSetSourcePointer = &SensorTemperatureCalDrift;		break;

	}

}

void RMH_ThermalViewer_Enable2DPlotDataSet(System::Object^ sender) {

	// This routine enables a 2D plot data set for plotting

	// Cast the sender object as a WinForms CheckBox object
	System::Windows::Forms::CheckBox^ CheckBox = (System::Windows::Forms::CheckBox^)sender;

	// Read the identification tag of the form CheckBox object
	unsigned char CheckBoxTag = Convert::ToInt16(CheckBox->Tag);

	// Check the CheckBox state
	if ((bool)CheckBox->Checked == false) {

		// Reset the data set line data rendering index offset value
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_ResetDataSetLineDataIndexRenderOffset(CheckBoxTag);

	}

	// Enable plotting of a selected data set index
	GlobalVariables::OpenGL2DPlot->RMH_OpenGL_EnablePlotOfDataSetx(CheckBoxTag, (bool)CheckBox->Checked);

}

void RMH_ThermalViewer_Load2DPlotLineColorDataToGlobalArrays() {

	// This routine loads the 2D plot line color data into the global arrays

	// Loop up to and including the maximum number of 2D plot data sets
	for (unsigned int i = 0; i < _2DPlotMaxNumberOfDataSets; i++) {

		// Load the color values of the 2D plot data lines into the global arrays
		Plot2DDataSetLineColorsR[i] = GlobalVariables::Plot2DDataSetColorPanels[i]->BackColor.R;
		Plot2DDataSetLineColorsG[i] = GlobalVariables::Plot2DDataSetColorPanels[i]->BackColor.G;
		Plot2DDataSetLineColorsB[i] = GlobalVariables::Plot2DDataSetColorPanels[i]->BackColor.B;

	}

}

void RMH_ThermalViewer_Load2DPlotSavedSessionLineColorData() {

	// This routine sets the saved session 2D plot line color data

	// Loop up to and including the maximum number of 2D plot data sets
	for (unsigned int i = 0; i < _2DPlotMaxNumberOfDataSets; i++) {

		// Set the 2D plot line color data on the visual panels
		GlobalVariables::Plot2DDataSetColorPanels[i]->BackColor = System::Drawing::Color::FromArgb(255, Plot2DDataSetLineColorsR[i], Plot2DDataSetLineColorsG[i], Plot2DDataSetLineColorsB[i]);

		// Set the plot data set line color
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_SetDataSetLineColor(i, Plot2DDataSetLineColorsR[i], Plot2DDataSetLineColorsG[i], Plot2DDataSetLineColorsB[i]);

	}

}

void RMH_ThermalViewer_Apply2DPlotDataSetSettings() {

	// This routine applies the start-up state of the 2D plot data set settings (data source and enable CheckBox) to the 2D plot
	// The settings controls are created with their CheckBoxes checked, but without raising the CheckBox event, so without this the
	// data sets of the 2D plot stay disabled (the plot does not start) until a setting has been changed manually

	// Loop up to and including the maximum number of 2D plot data sets
	for (unsigned int i = 0; i < _2DPlotMaxNumberOfDataSets; i++) {

		// Set the data source of the data set from the ComboBox selection
		if (GlobalVariables::Plot2DDataSetComboBoxs[i]->SelectedIndex >= 0) {

			RMH_ThermalViewer_Change2DPlotDataSetSource(GlobalVariables::Plot2DDataSetComboBoxs[i]);

		}

		// Enable or disable plotting of the data set from the CheckBox state
		RMH_ThermalViewer_Enable2DPlotDataSet(GlobalVariables::Plot2DDataSetCheckBoxs[i]);

	}

}

void RMH_ThermalViewer_Change2DPlotDataSetAndSettingsPanelColor(System::Object^ sender) {

	// This routine updates and sets the color of a 2D plot data set, as well as the color of the settings panel

	// Local flag variable
	bool ColorDialogAbortFlag = false;
	System::Drawing::Color^ SelectedColor;

	// Cast the sender object as a WinForms Panel object
	System::Windows::Forms::Panel^ PanelObject = (System::Windows::Forms::Panel^)sender;

	// Read the identification tag of the form Panel object
	unsigned char ColorPanelTag = Convert::ToInt16(PanelObject->Tag);

	// Open the color dialog and read the selected color
	SelectedColor = RMH_Winforms_ShowAndReadColorDialog(&ColorDialogAbortFlag);

	// Check the color dialog abort flag
	if (ColorDialogAbortFlag == false) {

		// Set the new selected color of the color panel
		PanelObject->BackColor = System::Drawing::Color::FromArgb(255, SelectedColor->R, SelectedColor->G, SelectedColor->B);

		// Set the plot data set line color
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_SetDataSetLineColor(ColorPanelTag, SelectedColor->R, SelectedColor->G, SelectedColor->B);

		// During a data logging session the Data Log window follows the new color
		if (DataLoggingIsRunningFlag == true && ColorPanelTag < _2DPlotMaxNumberOfDataSets) { DataLoggingStyleChangedFlag[ColorPanelTag] = true; }

	}

}

void RMH_ThermalViewer_Change2DPlotDataSetLineWidth(System::Object^ sender) {

	// This routine sets the line thickness of a 2D plot data set

	// Cast the sender object as a WinForms NumericUpDown object
	System::Windows::Forms::NumericUpDown^ NumericUpDownObject = (System::Windows::Forms::NumericUpDown^)sender;

	// Read the identification tag of the form NumericUpDown object
	unsigned char NumericUpDownTag = Convert::ToInt16(NumericUpDownObject->Tag);

	// Set the line thickness of the plot data set
	GlobalVariables::OpenGL2DPlot->RMH_OpenGL_SetDataSetLineWidth(NumericUpDownTag, (float)NumericUpDownObject->Value);

	// During a data logging session the Data Log window follows the new line width
	if (DataLoggingIsRunningFlag == true && NumericUpDownTag < _2DPlotMaxNumberOfDataSets) { DataLoggingStyleChangedFlag[NumericUpDownTag] = true; }

}

void RMH_ThermalViewer_Change2DPlotDataSetSource(System::Object^ sender) {

	// This routine sets a newly selected 2D plot data set source to the selected ComboBox index

	// Cast the sender object as a WinForms ComboBox object
	System::Windows::Forms::ComboBox^ ComboBox = (System::Windows::Forms::ComboBox^)sender;

	// Read the identification tag of the form ComboBox object
	unsigned char ComboBoxTag = Convert::ToInt16(ComboBox->Tag);

	// Selection of the 2D plot data set from the ComboBox tag ID
	switch (ComboBoxTag) {

		// Set the selected data set
		case _2DPlotDataSet_1:  RMH_ThermalViewer_Set2DPlotDataSetSource(&Plot2DDataSet1SourcePointer, ComboBox->SelectedIndex); break;
		case _2DPlotDataSet_2:  RMH_ThermalViewer_Set2DPlotDataSetSource(&Plot2DDataSet2SourcePointer, ComboBox->SelectedIndex); break;
		case _2DPlotDataSet_3:  RMH_ThermalViewer_Set2DPlotDataSetSource(&Plot2DDataSet3SourcePointer, ComboBox->SelectedIndex); break;
		case _2DPlotDataSet_4:  RMH_ThermalViewer_Set2DPlotDataSetSource(&Plot2DDataSet4SourcePointer, ComboBox->SelectedIndex); break;
		case _2DPlotDataSet_5:  RMH_ThermalViewer_Set2DPlotDataSetSource(&Plot2DDataSet5SourcePointer, ComboBox->SelectedIndex); break;
		case _2DPlotDataSet_6:  RMH_ThermalViewer_Set2DPlotDataSetSource(&Plot2DDataSet6SourcePointer, ComboBox->SelectedIndex); break;
		case _2DPlotDataSet_7:  RMH_ThermalViewer_Set2DPlotDataSetSource(&Plot2DDataSet7SourcePointer, ComboBox->SelectedIndex); break;
		case _2DPlotDataSet_8:  RMH_ThermalViewer_Set2DPlotDataSetSource(&Plot2DDataSet8SourcePointer, ComboBox->SelectedIndex); break;
		case _2DPlotDataSet_9:  RMH_ThermalViewer_Set2DPlotDataSetSource(&Plot2DDataSet9SourcePointer, ComboBox->SelectedIndex); break;
		case _2DPlotDataSet_10: RMH_ThermalViewer_Set2DPlotDataSetSource(&Plot2DDataSet10SourcePointer, ComboBox->SelectedIndex); break;

	}

}

void RMH_ThermalViewer_Update2DPlotLegendLabels() {

	// This routine updates and sets the legend labels of the 2D plot with the name and color of the data set

	// Read the temporary array data and sort the kernel array
	unsigned int DataSetCheckedIndex = 0;

	// Loop up to and including the maximum number of 2D plot data sets
	for (unsigned int i = 0; i < _2DPlotMaxNumberOfDataSets; i++) {

		// Make the 2D plot legend label visible
		GlobalVariables::Plot2DLegendLabels[DataSetCheckedIndex]->Visible = false;

		// Increment the data set index 
		DataSetCheckedIndex = DataSetCheckedIndex + 1;

	}

	// Reset the data set index 
	DataSetCheckedIndex = 0;

	// Loop up to and including the maximum number of 2D plot data sets
	for (unsigned int i = 0; i < _2DPlotMaxNumberOfDataSets; i++) {

		// Check which 2D plot data sets are active
		if (GlobalVariables::Plot2DDataSetCheckBoxs[i]->Checked == true) {

			// Make the 2D plot legend label visible
			GlobalVariables::Plot2DLegendLabels[DataSetCheckedIndex]->Visible = true;

			// Set the 2D plot legend text to the ComboBox data set text
			GlobalVariables::Plot2DLegendLabels[DataSetCheckedIndex]->Text = GlobalVariables::Plot2DDataSetComboBoxs[i]->Text;

			// Update the 2D plot legend text color
			GlobalVariables::Plot2DLegendLabels[DataSetCheckedIndex]->ForeColor = GlobalVariables::Plot2DDataSetColorPanels[i]->BackColor;

			// Increment the data set index 
			DataSetCheckedIndex = DataSetCheckedIndex + 1;

		}
		else {

			// Make the 2D plot legend label invisible
			GlobalVariables::Plot2DLegendLabels[DataSetCheckedIndex]->Visible = false;

			// Reset the 2D plot legend text color
			GlobalVariables::Plot2DLegendLabels[DataSetCheckedIndex]->ForeColor = System::Drawing::Color::FromArgb(255, 60, 60, 60);

		}

	}

}

// --------------------------- Data Logging Handling Routines ---------------------------- //

void RMH_ThermalViewer_SetDataLoggingSourcePointer(double** DataLoggingSourcePointer, unsigned char DataSource) {

	// This routine sets the given data logging data source pointer

	// Which data source is selected
	switch (DataSource) {

		// Set the data source pointer
		case _2DPlotDataSource_MaximumTemp:			*DataLoggingSourcePointer = &MaximumTemperature;				break;
		case _2DPlotDataSource_MinimumTemp:			*DataLoggingSourcePointer = &MinimumTemperature;				break;
		case _2DPlotDataSource_CenterTemp:			*DataLoggingSourcePointer = &CenterTemperature;					break;
		case _2DPlotDataSource_TempPoint1:			*DataLoggingSourcePointer = &TempMeasurementValues[0];			break;
		case _2DPlotDataSource_TempPoint2:			*DataLoggingSourcePointer = &TempMeasurementValues[1];			break;
		case _2DPlotDataSource_TempPoint3:			*DataLoggingSourcePointer = &TempMeasurementValues[2];			break;
		case _2DPlotDataSource_TempPoint4:			*DataLoggingSourcePointer = &TempMeasurementValues[3];			break;
		case _2DPlotDataSource_TempPoint5:			*DataLoggingSourcePointer = &TempMeasurementValues[4];			break;
		case _2DPlotDataSource_TempPoint6:			*DataLoggingSourcePointer = &TempMeasurementValues[5];			break;
		case _2DPlotDataSource_TempPoint7:			*DataLoggingSourcePointer = &TempMeasurementValues[6];			break;
		case _2DPlotDataSource_TempPoint8:			*DataLoggingSourcePointer = &TempMeasurementValues[7];			break;
		case _2DPlotDataSource_TempPoint9:			*DataLoggingSourcePointer = &TempMeasurementValues[8];			break;
		case _2DPlotDataSource_TempPoint10:			*DataLoggingSourcePointer = &TempMeasurementValues[9];			break;
		case _2DPlotDataSource_Line1MaxTemp:		*DataLoggingSourcePointer = &TempLinesMaxTempValues[0];			break;
		case _2DPlotDataSource_Line1MinTemp:		*DataLoggingSourcePointer = &TempLinesMinTempValues[0];			break;
		case _2DPlotDataSource_Line1AvgTemp:		*DataLoggingSourcePointer = &TempLinesAvgTempValues[0];			break;
		case _2DPlotDataSource_Line2MaxTemp:		*DataLoggingSourcePointer = &TempLinesMaxTempValues[1];			break;
		case _2DPlotDataSource_Line2MinTemp:		*DataLoggingSourcePointer = &TempLinesMinTempValues[1];			break;
		case _2DPlotDataSource_Line2AvgTemp:		*DataLoggingSourcePointer = &TempLinesAvgTempValues[1];			break;
		case _2DPlotDataSource_Line3MaxTemp:		*DataLoggingSourcePointer = &TempLinesMaxTempValues[2];			break;
		case _2DPlotDataSource_Line3MinTemp:		*DataLoggingSourcePointer = &TempLinesMinTempValues[2];			break;
		case _2DPlotDataSource_Line3AvgTemp:		*DataLoggingSourcePointer = &TempLinesAvgTempValues[2];			break;
		case _2DPlotDataSource_Line4MaxTemp:		*DataLoggingSourcePointer = &TempLinesMaxTempValues[3];			break;
		case _2DPlotDataSource_Line4MinTemp:		*DataLoggingSourcePointer = &TempLinesMinTempValues[3];			break;
		case _2DPlotDataSource_Line4AvgTemp:		*DataLoggingSourcePointer = &TempLinesAvgTempValues[3];			break;
		case _2DPlotDataSource_Line5MaxTemp:		*DataLoggingSourcePointer = &TempLinesMaxTempValues[4];			break;
		case _2DPlotDataSource_Line5MinTemp:		*DataLoggingSourcePointer = &TempLinesMinTempValues[4];			break;
		case _2DPlotDataSource_Line5AvgTemp:		*DataLoggingSourcePointer = &TempLinesAvgTempValues[4];			break;
		case _2DPlotDataSource_ROI1MaxTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[0].MaxValue;	break;
		case _2DPlotDataSource_ROI1MinTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[0].MinValue;	break;
		case _2DPlotDataSource_ROI1AvgTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[0].AvgValue;	break;
		case _2DPlotDataSource_ROI2MaxTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[1].MaxValue;	break;
		case _2DPlotDataSource_ROI2MinTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[1].MinValue;	break;
		case _2DPlotDataSource_ROI2AvgTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[1].AvgValue;	break;
		case _2DPlotDataSource_ROI3MaxTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[2].MaxValue;	break;
		case _2DPlotDataSource_ROI3MinTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[2].MinValue;	break;
		case _2DPlotDataSource_ROI3AvgTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[2].AvgValue;	break;
		case _2DPlotDataSource_ROI4MaxTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[3].MaxValue;	break;
		case _2DPlotDataSource_ROI4MinTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[3].MinValue;	break;
		case _2DPlotDataSource_ROI4AvgTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[3].AvgValue;	break;
		case _2DPlotDataSource_ROI5MaxTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[4].MaxValue;	break;
		case _2DPlotDataSource_ROI5MinTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[4].MinValue;	break;
		case _2DPlotDataSource_ROI5AvgTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[4].AvgValue;	break;
		case _2DPlotDataSource_ROI6MaxTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[5].MaxValue;	break;
		case _2DPlotDataSource_ROI6MinTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[5].MinValue;	break;
		case _2DPlotDataSource_ROI6AvgTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[5].AvgValue;	break;
		case _2DPlotDataSource_ROI7MaxTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[6].MaxValue;	break;
		case _2DPlotDataSource_ROI7MinTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[6].MinValue;	break;
		case _2DPlotDataSource_ROI7AvgTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[6].AvgValue;	break;
		case _2DPlotDataSource_ROI8MaxTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[7].MaxValue;	break;
		case _2DPlotDataSource_ROI8MinTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[7].MinValue;	break;
		case _2DPlotDataSource_ROI8AvgTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[7].AvgValue;	break;
		case _2DPlotDataSource_ROI9MaxTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[8].MaxValue;	break;
		case _2DPlotDataSource_ROI9MinTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[8].MinValue;	break;
		case _2DPlotDataSource_ROI9AvgTemp:			*DataLoggingSourcePointer = &ROIAreaPixelValues[8].AvgValue;	break;
		case _2DPlotDataSource_ROI10MaxTemp:		*DataLoggingSourcePointer = &ROIAreaPixelValues[9].MaxValue;	break;
		case _2DPlotDataSource_ROI10MinTemp:		*DataLoggingSourcePointer = &ROIAreaPixelValues[9].MinValue;	break;
		case _2DPlotDataSource_ROI10AvgTemp:		*DataLoggingSourcePointer = &ROIAreaPixelValues[9].AvgValue;	break;
		case _2DPlotDataSource_MousePositionTemp:   *DataLoggingSourcePointer = &CursorTemperature;					break;
		case _2DPlotDataSource_ThermalSensorDrift:  *DataLoggingSourcePointer = &SensorTemperatureCalDrift;			break;

	}

}

void RMH_ThermalViewer_ChangeDataLoggingDataSetSource(unsigned char DataSetIndex, unsigned char DataSourceIndex) {

	// This routine sets a data logging pointer to a selected data set source

	// Selection of the data logging data set
	switch (DataSetIndex) {

		// Set the data logging data set to the given data source
		case _2DPlotDataSet_1:  RMH_ThermalViewer_SetDataLoggingSourcePointer(&DataLoggingDataSet1SourcePointer, DataSourceIndex);  break;
		case _2DPlotDataSet_2:  RMH_ThermalViewer_SetDataLoggingSourcePointer(&DataLoggingDataSet2SourcePointer, DataSourceIndex);  break;
		case _2DPlotDataSet_3:  RMH_ThermalViewer_SetDataLoggingSourcePointer(&DataLoggingDataSet3SourcePointer, DataSourceIndex);  break;
		case _2DPlotDataSet_4:  RMH_ThermalViewer_SetDataLoggingSourcePointer(&DataLoggingDataSet4SourcePointer, DataSourceIndex);  break;
		case _2DPlotDataSet_5:  RMH_ThermalViewer_SetDataLoggingSourcePointer(&DataLoggingDataSet5SourcePointer, DataSourceIndex);  break;
		case _2DPlotDataSet_6:  RMH_ThermalViewer_SetDataLoggingSourcePointer(&DataLoggingDataSet6SourcePointer, DataSourceIndex);  break;
		case _2DPlotDataSet_7:  RMH_ThermalViewer_SetDataLoggingSourcePointer(&DataLoggingDataSet7SourcePointer, DataSourceIndex);  break;
		case _2DPlotDataSet_8:  RMH_ThermalViewer_SetDataLoggingSourcePointer(&DataLoggingDataSet8SourcePointer, DataSourceIndex);  break;
		case _2DPlotDataSet_9:  RMH_ThermalViewer_SetDataLoggingSourcePointer(&DataLoggingDataSet9SourcePointer, DataSourceIndex);  break;
		case _2DPlotDataSet_10: RMH_ThermalViewer_SetDataLoggingSourcePointer(&DataLoggingDataSet10SourcePointer, DataSourceIndex); break;

	}

}

double* RMH_ThermalViewer_GetDataLoggingSourcePointerFromIndex(unsigned char DataSourceIndex) {

	// This routine returns a selected data logging data source pointer

	// Read the temporary array data and sort the kernel array
	double* ReturnPointer;

	// Selection of the data source pointer index
	switch (DataSourceIndex) {

		// Set the return pointer to the current data logging source pointer
		case _2DPlotDataSet_1:   ReturnPointer = DataLoggingDataSet1SourcePointer;   break;
		case _2DPlotDataSet_2:   ReturnPointer = DataLoggingDataSet2SourcePointer;   break;
		case _2DPlotDataSet_3:   ReturnPointer = DataLoggingDataSet3SourcePointer;   break;
		case _2DPlotDataSet_4:   ReturnPointer = DataLoggingDataSet4SourcePointer;   break;
		case _2DPlotDataSet_5:   ReturnPointer = DataLoggingDataSet5SourcePointer;   break;
		case _2DPlotDataSet_6:   ReturnPointer = DataLoggingDataSet6SourcePointer;   break;
		case _2DPlotDataSet_7:   ReturnPointer = DataLoggingDataSet7SourcePointer;   break;
		case _2DPlotDataSet_8:   ReturnPointer = DataLoggingDataSet8SourcePointer;   break;
		case _2DPlotDataSet_9:   ReturnPointer = DataLoggingDataSet9SourcePointer;   break;
		case _2DPlotDataSet_10:  ReturnPointer = DataLoggingDataSet10SourcePointer;  break;
	
	}

	// Return the data logging data source pointer
	return ReturnPointer;

}

void RMH_ThermalViewer_UpdateDataLoggingDefaultSaveFilePath(System::Windows::Forms::Label^ DefaultPathString) {

	// This routine updates the file location where the data logging CSV file is saved

	// Read the temporary array data and sort the kernel array
	System::String^ SaveFilePathString;

	// Read the selected default save file path for data logging 
	SaveFilePathString = RMH_Winforms_GetSaveFileDialogDirectory();

	// Check whether a path was selected, or whether the dialog was closed
	if (SaveFilePathString == "None") {

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "No New Default Data Logging File Path Was Choosen!", _StatusMessageType_Warning);

	}
	else {

		// Update the default data logging path
		GlobalVariables::LoggingCSVDefaultPath = SaveFilePathString;

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "New Default Data Logging File Path Was Choosen.", _StatusMessageType_Success);

	}

	// Update the default data logging file path string 
	DefaultPathString->Text = "Default Save File Path:  " + GlobalVariables::LoggingCSVDefaultPath;

}

static bool RMH_ThermalViewer_ConfirmDataLoggingSampleLimit(double ExpectedSamples, double TotalSec, double IntervalSec) {

	// Shows the warning window for a data logging session with more samples than the Data Log window shows. Returns true when the user presses Start.

	int Hours = (int)(TotalSec / 3600.0);
	int Minutes = (int)((TotalSec - (double)Hours * 3600.0) / 60.0);
	int Seconds = (int)(TotalSec - (double)Hours * 3600.0 - (double)Minutes * 60.0);

#if _DataLogView_ThinOldPoints == 1
	System::String^ ViewLimitText =
		"The Data Log window keeps at most " + System::Convert::ToString(_DataLogView_MaxPlotPoints) + " points per line in the graph and shows the newest " +
		System::Convert::ToString(_DataLogView_MaxRows) + " rows in the table. When a session is longer than that, the oldest part of the graph is thinned out " +
		"(of every few neighbouring points the lowest and the highest are kept, so peaks and dips stay visible) and the oldest rows leave the table.\n\n";
#else
	System::String^ ViewLimitText =
		"The Data Log window shows at most the newest " + System::Convert::ToString(_DataLogView_MaxPlotPoints) + " samples in the graph and the newest " +
		System::Convert::ToString(_DataLogView_MaxRows) + " rows in the table. When a session is longer than that, the oldest samples scroll off the left side " +
		"of the graph and out of the table.\n\n";
#endif

	System::String^ MessageText =
		"This data logging session is set to about " + System::Convert::ToString((long long)ExpectedSamples) + " samples (" +
		System::Convert::ToString(Hours) + " hours, " + System::Convert::ToString(Minutes) + " minutes and " + System::Convert::ToString(Seconds) +
		" seconds, one sample every " + System::Convert::ToString(IntervalSec) + " seconds).\n\n" +
		ViewLimitText +
		"No data is lost: every sample is saved in the log file.\n\n" +
		"Press Start to start logging, or Cancel to change the sample interval or the duration first (Settings -> Data Logging Session Settings).";

	System::Windows::Forms::Form^ Dialog = gcnew System::Windows::Forms::Form();
	Dialog->Text = "Data Logging - Many Samples";
	Dialog->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
	Dialog->StartPosition = System::Windows::Forms::FormStartPosition::CenterScreen;
	Dialog->MaximizeBox = false;
	Dialog->MinimizeBox = false;
	Dialog->ShowInTaskbar = false;
	Dialog->ClientSize = System::Drawing::Size(500, 270);

	System::Windows::Forms::Label^ MessageLabel = gcnew System::Windows::Forms::Label();
	MessageLabel->Location = System::Drawing::Point(15, 15);
	MessageLabel->Size = System::Drawing::Size(470, 200);
	MessageLabel->Text = MessageText;
	Dialog->Controls->Add(MessageLabel);

	System::Windows::Forms::Button^ StartButton = gcnew System::Windows::Forms::Button();
	StartButton->Text = "Start";
	StartButton->Location = System::Drawing::Point(290, 228);
	StartButton->Size = System::Drawing::Size(90, 28);
	StartButton->DialogResult = System::Windows::Forms::DialogResult::OK;
	Dialog->Controls->Add(StartButton);

	System::Windows::Forms::Button^ CancelButton = gcnew System::Windows::Forms::Button();
	CancelButton->Text = "Cancel";
	CancelButton->Location = System::Drawing::Point(395, 228);
	CancelButton->Size = System::Drawing::Size(90, 28);
	CancelButton->DialogResult = System::Windows::Forms::DialogResult::Cancel;
	Dialog->Controls->Add(CancelButton);

	Dialog->AcceptButton = StartButton;
	Dialog->CancelButton = CancelButton;

	return (Dialog->ShowDialog() == System::Windows::Forms::DialogResult::OK);

}

static unsigned long RMH_ThermalViewer_ReadSessionDurationMilliSec() {

	// Reads the data logging session duration (hours, minutes, seconds) from the 'Data Logging Session Settings' and returns it in milliseconds
	// (calculated in unsigned long - the hours value goes up to 719, which is more than a signed 32 bit integer can hold in milliseconds)
	unsigned long Hours = (unsigned long)System::Decimal::ToInt32(GlobalVariables::GlobalDataLoggingDurationHourUpDown->Value);
	unsigned long Minutes = (unsigned long)System::Decimal::ToInt32(GlobalVariables::GlobalDataLoggingDurationMinuteUpDown->Value);
	unsigned long Seconds = (unsigned long)System::Decimal::ToInt32(GlobalVariables::GlobalDataLoggingDurationSecondsUpDown->Value);

	return (Hours * 3600000UL) + (Minutes * 60000UL) + (Seconds * 1000UL);

}

static unsigned long RMH_ThermalViewer_ReadSessionIntervalMilliSec() {

	// Reads the data logging sample interval (seconds) from the 'Data Logging Session Settings' and returns it in milliseconds (rounded, 0.29 s must not become 289 ms)
	return (unsigned long)(System::Decimal::ToDouble(GlobalVariables::GlobalDataLoggingIntervalUpDown->Value) * 1000.0 + 0.5);

}

// ----------------------- Data Logging Temporary Session File Handling (crash recovery) ----------------------- //

static System::String^ RMH_ThermalViewer_GetDataLoggingTempFolder() {

	// Returns the folder where a data logging session is written while it runs (and where unsaved sessions are looked for at start-up)
	// (The TEMP environment variable is used because "GetTempPath" is renamed to "GetTempPathW" by the Windows headers)
	System::String^ TempBase = System::Environment::GetEnvironmentVariable("TEMP");
	if (TempBase == nullptr || TempBase->Length == 0) { TempBase = System::Environment::GetFolderPath(System::Environment::SpecialFolder::LocalApplicationData); }

	return System::IO::Path::Combine(TempBase, "IRCAMThermalViewer_DataLogging");

}

// The data of a session that was answered No is kept in the graph cache. When Save Log File saves that data to a file of the user, the graph keeps following the cache file
// (so nothing is read again and the markers and cursors stay), but the data is saved: GlobalVariables::DataLoggingSavedCacheFilePath / ...CopyPath remember which cache file
// was saved and where (managed handles cannot be global variables in C++/CLI, so they are members of GlobalVariables).

static System::String^ RMH_ThermalViewer_GetDataLoggingGraphCacheFolder() {

	// Returns the folder where the data of a data logging session is kept when the user answered "No" to the question to save the session. The graph of the
	// Data Log window still shows that data, so the data is kept here to be stored in an IRCAM session file. It is a sub folder, so the crash recovery at start-up
	// (which only looks in the folder above it) does not offer it. The folder is emptied by the next data logging session that is not saved and at start-up.
	return System::IO::Path::Combine(RMH_ThermalViewer_GetDataLoggingTempFolder(), "GraphCache");

}

static void RMH_ThermalViewer_ClearDataLoggingGraphCache() {

	GlobalVariables::DataLoggingSavedCacheFilePath = nullptr;
	GlobalVariables::DataLoggingSavedCacheCopyPath = nullptr;

	try {

		System::String^ CacheFolder = RMH_ThermalViewer_GetDataLoggingGraphCacheFolder();
		if (System::IO::Directory::Exists(CacheFolder) == false) { return; }

		cli::array<System::String^>^ CacheFiles = System::IO::Directory::GetFiles(CacheFolder);

		for (int i = 0; i < CacheFiles->Length; i++) {
			try { System::IO::File::Delete(CacheFiles[i]); }
			catch (System::Exception^) {}
		}

	}
	catch (System::Exception^) {}

}

static void RMH_ThermalViewer_ReleaseDataLoggingSessionLock() {

	// Closes the lock file of the session (the file is deleted by Windows when it is closed). Does nothing when there is no lock.
	System::IO::FileStream^ LockStream = GlobalVariables::DataLoggingSessionLockStream;
	GlobalVariables::DataLoggingSessionLockStream = nullptr;

	if (LockStream != nullptr) {

		try { LockStream->Close(); }
		catch (System::Exception^) {}

	}

}

static void RMH_ThermalViewer_AcquireDataLoggingSessionLock(System::String^ SessionFilePath) {

	// While a session runs, a small lock file "<session file name>.lock" is kept open next to the temporary session file. It tells another instance of the
	// program (crash recovery at its start-up) that the session file is in use. Windows closes and deletes the lock file when this program ends, also after a
	// crash or when the process is killed - then the lock is gone and the session file is offered for recovery. After a power loss the lock file stays, but nothing
	// holds it open, so it counts as not in use. A lock file that cannot be created is not an error: the session is logged without it.
	RMH_ThermalViewer_ReleaseDataLoggingSessionLock();

	try {

		GlobalVariables::DataLoggingSessionLockStream = gcnew System::IO::FileStream(SessionFilePath + ".lock", System::IO::FileMode::Create, System::IO::FileAccess::Write,
			System::IO::FileShare::Read, 1, System::IO::FileOptions::DeleteOnClose);

	}
	catch (System::Exception^) {

		GlobalVariables::DataLoggingSessionLockStream = nullptr;

	}

}

static bool RMH_ThermalViewer_SessionFileIsInUse(System::String^ SessionFilePath) {

	// True when another running instance of the program holds the lock file of this session (it is then logging to the session file right now)
	System::String^ LockPath = SessionFilePath + ".lock";

	if (System::IO::File::Exists(LockPath) == false) { return false; }

	try {

		// Opening for writing is refused while the lock is held (the holder shares the file for reading only)
		System::IO::FileStream^ Probe = gcnew System::IO::FileStream(LockPath, System::IO::FileMode::Open, System::IO::FileAccess::Write, System::IO::FileShare::ReadWrite);
		Probe->Close();

		// The lock file is there, but nothing holds it (left behind by a power loss)
		return false;

	}
	catch (System::IO::FileNotFoundException^) { return false; }
	catch (System::Exception^) { return true; }

}

void RMH_ThermalViewer_StartDataLogging(bool AskUserAboutSampleLimit) {

	// This routine configures the data logging session and starts data logging

	// Local variables
	unsigned int SelectedSourceIndex = 0;
	unsigned char DataLoggingDataSetIndex = 0;
	std::vector<std::string> CSVFileHeaderStrings = { "Sample", "Time(ms)", "N/A", "N/A", "N/A", "N/A", "N/A", "N/A", "N/A", "N/A", "N/A", "N/A" };

	// The previous session is still finishing (waiting for the save / discard answer)
	if (GlobalVariables::GlobalDataLoggingThread->IsBusy == true && DataLoggingIsRunningFlag == false) {

		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "The Previous Data Logging Session Is Still Finishing - Try Again In A Moment.", _StatusMessageType_Warning);
		return;

	}

	// Check the data logging is running flag
	if (DataLoggingIsRunningFlag == false) {

		// The Data Log window already shows a log (a logged session, or a log file that was opened): a new session replaces it in the graph, so the user is asked first.
		// Not for an automatic start (alarm / trigger event): nobody is there to answer.
		if (AskUserAboutSampleLimit == true && GlobalVariables::DataLoggingGraphLogFileGetter != nullptr) {

			System::String^ ShownLogFile = nullptr;
			try { ShownLogFile = GlobalVariables::DataLoggingGraphLogFileGetter->Invoke(); }
			catch (System::Exception^) { ShownLogFile = nullptr; }

			if (ShownLogFile != nullptr && ShownLogFile->Length > 0) {

				// The data of a session that was answered No counts as saved when Save Log File saved it to a file afterwards (the graph still follows the cache file)
				bool NotSaved = RMH_ThermalViewer_GraphCacheFileIsNotSaved(ShownLogFile);
				System::String^ SavedCopy = RMH_ThermalViewer_GetSavedCopyOfGraphCacheFile(ShownLogFile);

				// A log file that is saved, but the graph was changed after that (markers, cursors, title, notes): ask whether to save the changes first. This question replaces the
				// "Are you sure" question below (Yes = save and start, No = start without saving, Cancel = do not start).
				bool ChangesAsked = false;

				if (NotSaved == false && GlobalVariables::DataLoggingGraphChangedGetter != nullptr) {

					bool GraphChanged = false;
					try { GraphChanged = GlobalVariables::DataLoggingGraphChangedGetter->Invoke(); }
					catch (System::Exception^) { GraphChanged = false; }

					if (GraphChanged == true) {

						ChangesAsked = true;

						System::Windows::Forms::DialogResult ChangedAnswer = System::Windows::Forms::MessageBox::Show(
							"The graph shows this saved log file:\n" + System::IO::Path::GetFileName(ShownLogFile) + "\n\nYou changed markers, cursors, title or notes since the last save.\n\nSave them first?\n\nYes: the Save window opens (choose a file type 'with markers, cursors and zoom' to keep them), then the new data logging session starts.\nNo: the new data logging session starts without saving (the changes are lost, the file on your computer stays as it was saved).\nCancel: the new data logging session is not started.",
							"Start Logging", System::Windows::Forms::MessageBoxButtons::YesNoCancel, System::Windows::Forms::MessageBoxIcon::Question, System::Windows::Forms::MessageBoxDefaultButton::Button3);

						bool StartAnyway = (ChangedAnswer != System::Windows::Forms::DialogResult::Cancel);

						if (ChangedAnswer == System::Windows::Forms::DialogResult::Yes) {

							bool Saved = false;

							if (GlobalVariables::DataLoggingGraphSaveAction != nullptr) {

								try { Saved = GlobalVariables::DataLoggingGraphSaveAction->Invoke(); }
								catch (System::Exception^) { Saved = false; }

							}

							if (Saved == false) { StartAnyway = false; }

						}

						if (StartAnyway == false) {

							RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging Was Not Started.", _StatusMessageType_Normal);
							return;

						}

					}

				}

				System::String^ Question = "The graph already shows a logged session:\n" + System::IO::Path::GetFileName((SavedCopy != nullptr) ? SavedCopy : ShownLogFile) + "\n\n";

				if (NotSaved == true) { Question += "It is not saved. Starting a new data logging session replaces it in the graph and its data is lost (use Save Log File first to keep it).\n\n"; }
				else { Question += "Starting a new session removes it from the graph and shows the new session instead. The file stays on your computer unchanged, and you can open it again with Open Log File.\n\n"; }

				Question += "Are you sure you want to start a new data logging session?";

				if (ChangesAsked == false && System::Windows::Forms::MessageBox::Show(Question, "Start Logging", System::Windows::Forms::MessageBoxButtons::YesNo, System::Windows::Forms::MessageBoxIcon::Question, System::Windows::Forms::MessageBoxDefaultButton::Button2) != System::Windows::Forms::DialogResult::Yes) {

					RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging Was Not Started.", _StatusMessageType_Normal);
					return;

				}

			}

		}

		// Warn when the session has more samples than the Data Log window shows (the oldest scroll off the screen, all samples are saved in the file)
		double SessionTotalSec = System::Decimal::ToDouble(GlobalVariables::GlobalDataLoggingDurationHourUpDown->Value) * 3600.0 +
			System::Decimal::ToDouble(GlobalVariables::GlobalDataLoggingDurationMinuteUpDown->Value) * 60.0 +
			System::Decimal::ToDouble(GlobalVariables::GlobalDataLoggingDurationSecondsUpDown->Value);
		double SessionIntervalSec = System::Decimal::ToDouble(GlobalVariables::GlobalDataLoggingIntervalUpDown->Value);

		if (SessionIntervalSec > 0.0 && (SessionTotalSec / SessionIntervalSec) > (double)_DataLogView_MaxPlotPoints) {

			if (AskUserAboutSampleLimit == true) {

				// Cancel: do not start, so the interval or duration can be changed
				if (RMH_ThermalViewer_ConfirmDataLoggingSampleLimit(SessionTotalSec / SessionIntervalSec, SessionTotalSec, SessionIntervalSec) == false) {

					RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging Was Not Started.", _StatusMessageType_Normal);
					return;

				}

			}
			else {

				// Automatic start (alarm / trigger event): no window, status message only
				RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea,
					"Data Logging Session Has More Samples Than The Data Log Window Shows (Oldest Scroll Off The Screen). All Samples Are Saved In The Log File.", _StatusMessageType_Warning);

			}

		}

		// Reset the data logging duration timer variable
		DataLoggingDurationTimerMilliSec = 0;

		// Reset the number of active data logging sets
		DataLoggingNumberOfActiveSets = 0;

		// Reset the live data logging column state (column source names, enable state and source changed flags)
		GlobalVariables::DataLoggingColumnSourceNames = gcnew cli::array<System::String^>(_2DPlotMaxNumberOfDataSets);
		for (unsigned int i = 0; i < _2DPlotMaxNumberOfDataSets; i++) {

			DataLoggingColumnDataSetIndex[i] = (unsigned char)i;
			DataLoggingColumnEnabled[i] = true;
			DataLoggingColumnSourceChangedFlag[i] = false;
			DataLoggingStyleChangedFlag[i] = false;
			GlobalVariables::DataLoggingColumnSourceNames[i] = "";

		}

		// Read the duration of the data logging session in milliseconds (the duration can be changed again while the session runs - see RMH_ThermalViewer_UpdateDataLoggingSessionDuration)
		DataLoggingSessionDurationMilliSec = RMH_ThermalViewer_ReadSessionDurationMilliSec();

		// Set the execution interval variable of the data logging thread
		DataLoggingIntervalMilliSec = RMH_ThermalViewer_ReadSessionIntervalMilliSec();

		// ----------------------------------- Format Data Logging Plot Data Set Pointers ----------------------------------- //

		// Loop up to and including the maximum number of 2D plot data sets
		for (unsigned int i = 0; i < _2DPlotMaxNumberOfDataSets; i++) {

			// Check whether the data set is active for data logging
			if (GlobalVariables::Plot2DDataSetCheckBoxs[i]->Checked == true) {

				// Read the combobox data source index of the active data set
				SelectedSourceIndex = GlobalVariables::Plot2DDataSetComboBoxs[i]->SelectedIndex;

				// Set the data logging data set to the selected combobox data source
				RMH_ThermalViewer_ChangeDataLoggingDataSetSource(DataLoggingDataSetIndex, SelectedSourceIndex);

				// Store the data set source description in the CSV header string array
				CSVFileHeaderStrings[DataLoggingDataSetIndex + 2] = RMH_Conversion_SystemStringToStdString(GlobalVariables::Plot2DDataSetComboBoxs[i]->Text);

				// Remember which plot data set feeds this data logging column - used when the plot data set settings are changed while the session runs
				DataLoggingColumnDataSetIndex[DataLoggingDataSetIndex] = (unsigned char)i;
				GlobalVariables::DataLoggingColumnSourceNames[DataLoggingDataSetIndex] = GlobalVariables::Plot2DDataSetComboBoxs[i]->Text;

				// Increment the data logging data set index variable
				DataLoggingDataSetIndex = DataLoggingDataSetIndex + 1;

				// Increment the counter variable of the number of active data logging sets
				DataLoggingNumberOfActiveSets = DataLoggingNumberOfActiveSets + 1;

			}

		}

		// -------------------------------- Generate And Format The Data Logging Session CSV File -------------------------------- //

		// Format the data identification string of the file (DataLogSession_ddMMMyyyy_HH-mm-ss, for example DataLogSession_12Nov2026_09-57-39.txt)
		// The invariant culture gives the English month abbreviation (Jan, Feb, Mar, Apr, May, Jun, Jul, Aug, Sep, Oct, Nov, Dec) on every PC
		System::String^ FileName = System::DateTime::Now.ToString("ddMMMyyyy_HH-mm-ss", System::Globalization::CultureInfo::InvariantCulture);

		// Format the file name of the data logging session
		GlobalVariables::DataLoggingSessionFileNameString = "DataLogSession_" + FileName + ".txt";

		// The session is first written to a temporary file - the user decides when the session stops whether it is saved
		// (if the program stops unexpectedly, the file is offered for recovery at the next start-up - see RMH_ThermalViewer_CheckForUnsavedDataLoggingSessions)
		System::String^ TempFolder = RMH_ThermalViewer_GetDataLoggingTempFolder();
		System::IO::Directory::CreateDirectory(TempFolder);
		GlobalVariables::DataLoggingSessionFolderString = TempFolder;

		// Mark the session file as in use (held until the session is finished - see RMH_ThermalViewer_FinishDataLoggingSession)
		RMH_ThermalViewer_AcquireDataLoggingSessionLock(System::IO::Path::Combine(TempFolder, GlobalVariables::DataLoggingSessionFileNameString));

		// Generate the data logging CSV file with the associated file header
		RMH_Winforms_WriteHeaderStringsToCSVFile(RMH_Conversion_SystemStringToStdString(GlobalVariables::DataLoggingSessionFolderString), 
			RMH_Conversion_SystemStringToStdString(GlobalVariables::DataLoggingSessionFileNameString), CSVFileHeaderStrings, DataLoggingNumberOfActiveSets + 2, GlobalVariables::DataLoggingCSVDelimiterString);

		// -------------------------------------------------------------------------------------------------------------------- //

		// Update the data logging is running flag
		DataLoggingIsRunningFlag = true;

		// Start Data Logging Thread Process
		GlobalVariables::GlobalDataLoggingThread->RunWorkerAsync();

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging Has Started.", _StatusMessageType_Success);

	}
	else {

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging Is Already Running!", _StatusMessageType_Warning);

	}

}

static void RMH_ThermalViewer_WarnLiveSampleLimit() {

	// After a live change of the duration or the interval: status message (no window) when the session has more samples than the Data Log window shows
	// (the oldest part is thinned out or scrolls off the screen, see _DataLogView_ThinOldPoints; all samples are saved in the log file)
	double IntervalSec = (double)DataLoggingIntervalMilliSec / 1000.0;
	double TotalSec = (double)DataLoggingSessionDurationMilliSec / 1000.0;

	if (IntervalSec > 0.0 && (TotalSec / IntervalSec) > (double)_DataLogView_MaxPlotPoints) {

#if _DataLogView_ThinOldPoints == 1
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea,
			"Data Logging Session Now Has About " + std::to_string((long long)(TotalSec / IntervalSec)) + " Samples - More Than The Data Log Window Shows In Full Detail (The Oldest Part Of The Graph Is Thinned Out, Peaks And Dips Are Kept). All Samples Are Saved In The Log File.", _StatusMessageType_Warning);
#else
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea,
			"Data Logging Session Now Has About " + std::to_string((long long)(TotalSec / IntervalSec)) + " Samples - More Than The Data Log Window Shows (Oldest Scroll Off The Screen). All Samples Are Saved In The Log File.", _StatusMessageType_Warning);
#endif

	}

}

void RMH_ThermalViewer_UpdateDataLoggingSampleInterval() {

	// This routine is called (GUI thread) when the sample interval of the 'Data Logging Session Settings' is changed.
	// While a session runs, the new interval is used at once: the logging thread reads it in every 50 ms step of its wait, so a sample that is being waited for
	// is taken when the new interval is over (counted from the previous sample; a shorter interval that is already over gives the sample at once).
	// The time of the samples in the file (Time(ms)) is the real time that has passed, so it stays correct with a changing interval.

	// Nothing to do when no session runs - the interval is read when the next session starts
	if (DataLoggingIsRunningFlag == false) { return; }

	unsigned long NewIntervalMilliSec = RMH_ThermalViewer_ReadSessionIntervalMilliSec();

	// The minimum of the interval box is 0.04 s - never an interval of 0 (a 32 bit write is atomic, the logging thread reads it in every step)
	if (NewIntervalMilliSec < 40) { NewIntervalMilliSec = 40; }

	DataLoggingIntervalMilliSec = NewIntervalMilliSec;

	double NewIntervalSec = (double)NewIntervalMilliSec / 1000.0;

	RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging Sample Interval Changed To " + RMH_Conversion_SystemStringToStdString(NewIntervalSec.ToString("0.0##")) + " s (Used From The Next Sample).", _StatusMessageType_Normal);

	RMH_ThermalViewer_WarnLiveSampleLimit();

}

void RMH_ThermalViewer_UpdateDataLoggingSessionDuration() {

	// This routine is called (GUI thread) when the duration of the 'Data Logging Session Settings' is changed.
	// While a session runs, a new duration is used at once. It is the total length of the session, counted from the moment the session was started:
	// 1 minute changed to 1 hour after 20 seconds -> the session keeps logging until 1 hour after the start (not 1 hour after the change).
	// A duration that is not longer than the time already logged is NOT accepted: a warning is shown and the duration is set back (the session keeps running).

	// Set while the duration boxes are set back - the ValueChanged events of that must not run this routine again
	static bool DurationBoxesAreBeingSetBack = false;

	if (DurationBoxesAreBeingSetBack == true) { return; }

	// Nothing to do when no session runs - the duration is read when the next session starts
	if (DataLoggingIsRunningFlag == false) { return; }

	unsigned long NewDurationMilliSec = RMH_ThermalViewer_ReadSessionDurationMilliSec();
	unsigned long LoggedMilliSec = DataLoggingDurationTimerMilliSec;
	unsigned long CurrentDurationMilliSec = DataLoggingSessionDurationMilliSec;

	// The new duration is not longer than the time that is already logged
	if (NewDurationMilliSec <= LoggedMilliSec) {

		System::TimeSpan Logged = System::TimeSpan::FromMilliseconds((double)LoggedMilliSec);
		System::TimeSpan Requested = System::TimeSpan::FromMilliseconds((double)NewDurationMilliSec);
		System::TimeSpan Current = System::TimeSpan::FromMilliseconds((double)CurrentDurationMilliSec);

		System::String^ LoggedText = System::Convert::ToString((int)Logged.TotalHours) + ":" + Logged.Minutes.ToString("00") + ":" + Logged.Seconds.ToString("00");
		System::String^ RequestedText = System::Convert::ToString((int)Requested.TotalHours) + ":" + Requested.Minutes.ToString("00") + ":" + Requested.Seconds.ToString("00");
		System::String^ CurrentText = System::Convert::ToString((int)Current.TotalHours) + ":" + Current.Minutes.ToString("00") + ":" + Current.Seconds.ToString("00");

		// Set the duration boxes back to the duration of the running session first (the session keeps running while the window is open)
		DurationBoxesAreBeingSetBack = true;

		try {

			GlobalVariables::GlobalDataLoggingDurationHourUpDown->Value = System::Decimal((int)(CurrentDurationMilliSec / 3600000UL));
			GlobalVariables::GlobalDataLoggingDurationMinuteUpDown->Value = System::Decimal((int)((CurrentDurationMilliSec % 3600000UL) / 60000UL));
			GlobalVariables::GlobalDataLoggingDurationSecondsUpDown->Value = System::Decimal((int)((CurrentDurationMilliSec % 60000UL) / 1000UL));

		}
		catch (System::Exception^) {}

		DurationBoxesAreBeingSetBack = false;

		System::Windows::Forms::MessageBox::Show(
			"The duration of a running data logging session cannot be set shorter than the time that is already logged (or equal to it).\n\n"
			"Time already logged: " + LoggedText + "\nDuration you set: " + RequestedText + "\n\n"
			"The duration is set back to " + CurrentText + " and the session keeps running. Set a duration that is longer than the logged time (for example change the minutes or hours first, then the others), or press Stop Logging to end the session.",
			"Data Logging Session Duration", System::Windows::Forms::MessageBoxButtons::OK, System::Windows::Forms::MessageBoxIcon::Warning);

		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging Session Duration Was Not Changed - It Cannot Be Shorter Than The Time Already Logged (" + RMH_Conversion_SystemStringToStdString(LoggedText) + ").", _StatusMessageType_Warning);

		return;

	}

	// The logging thread reads this variable once per sample (a 32 bit write is atomic)
	DataLoggingSessionDurationMilliSec = NewDurationMilliSec;

	System::TimeSpan NewDuration = System::TimeSpan::FromMilliseconds((double)NewDurationMilliSec);
	System::String^ DurationText = System::Convert::ToString((int)NewDuration.TotalHours) + ":" + NewDuration.Minutes.ToString("00") + ":" + NewDuration.Seconds.ToString("00");

	RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging Session Duration Changed To " + RMH_Conversion_SystemStringToStdString(DurationText) + " (Counted From The Start Of The Session).", _StatusMessageType_Normal);

	RMH_ThermalViewer_WarnLiveSampleLimit();

}

void RMH_ThermalViewer_ApplyLiveDataLoggingDataSetChange(System::Object^ sender, bool IsSourceChange) {

	// This routine is called (GUI thread) when a setting of the 'Temperature Plot Data Set Settings' is changed (data set CheckBox or data source ComboBox).
	// While a session runs the change is also applied to the data logging:
	//   - CheckBox checked for a data set that is not part of the session: a NEW COLUMN is added to the session. It is logged from the next sample on (the
	//     note line #column=name in the file tells the Data Log window to add the column, the rows before have no value in it)
	//   - CheckBox unchecked: the column stays in the file and NaN is logged in it (a gap in the graph) until the CheckBox is checked again
	//   - Source changed: the column is logged from the new source from the next sample on (the note line renames the column in the Data Log window)
	// The line color and line width of the plot data sets are changed in the plot at once (not in this routine); see DataLoggingStyleChangedFlag.

	// Nothing to do when no session runs - the settings are read when the next session starts
	if (DataLoggingIsRunningFlag == false) { return; }

	System::Windows::Forms::Control^ SenderControl = (System::Windows::Forms::Control^)sender;
	unsigned int DataSetIndex = (unsigned int)Convert::ToInt16(SenderControl->Tag);
	if (DataSetIndex >= _2DPlotMaxNumberOfDataSets) { return; }

	System::Windows::Forms::ComboBox^ SourceComboBox = GlobalVariables::Plot2DDataSetComboBoxs[DataSetIndex];
	System::Windows::Forms::CheckBox^ EnableCheckBox = GlobalVariables::Plot2DDataSetCheckBoxs[DataSetIndex];

	std::string DataSetName = "Plot Data Set " + std::to_string(DataSetIndex + 1);

	// The number of columns is read once (it is only changed here, on the GUI thread)
	unsigned int ActiveSets = DataLoggingNumberOfActiveSets;

	// Find the data logging column of this plot data set
	int Column = -1;
	for (unsigned int c = 0; c < ActiveSets; c++) {

		if (DataLoggingColumnDataSetIndex[c] == DataSetIndex) { Column = (int)c; break; }

	}

	// ---------------------- The data set is not part of the running session: add it as a new column ---------------------- //

	if (Column < 0) {

		// Only a checked data set is logged
		if (EnableCheckBox->Checked == false) { return; }

		if (SourceComboBox->SelectedIndex < 0) {

			RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging: " + DataSetName + " Has No Data Source Selected - It Is Not Logged.", _StatusMessageType_Warning);
			return;

		}

		if (ActiveSets >= _2DPlotMaxNumberOfDataSets) { return; }

		Column = (int)ActiveSets;

		// Everything of the new column is set first, the number of columns is increased last - the logging thread reads the number once per sample
		DataLoggingColumnDataSetIndex[Column] = (unsigned char)DataSetIndex;
		GlobalVariables::DataLoggingColumnSourceNames[Column] = SourceComboBox->GetItemText(SourceComboBox->SelectedItem);
		RMH_ThermalViewer_ChangeDataLoggingDataSetSource((unsigned char)Column, (unsigned char)SourceComboBox->SelectedIndex);
		DataLoggingColumnEnabled[Column] = true;
		DataLoggingColumnSourceChangedFlag[Column] = true;		// The logging thread writes the note line (#column=name) that adds the column in the Data Log window
		DataLoggingNumberOfActiveSets = (unsigned char)(Column + 1);

		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging: " + DataSetName + " Added To The Session ('" + RMH_Conversion_SystemStringToStdString(GlobalVariables::DataLoggingColumnSourceNames[Column]) + "') - Logged From The Next Sample.", _StatusMessageType_Success);

		return;

	}

	// ---------------------- The data set is part of the running session ---------------------- //

	if (IsSourceChange == true) {

		if (SourceComboBox->SelectedIndex < 0) { return; }

		// Name first, then the pointer, then the flag - the logging thread reads them in the opposite order
		GlobalVariables::DataLoggingColumnSourceNames[Column] = SourceComboBox->GetItemText(SourceComboBox->SelectedItem);
		RMH_ThermalViewer_ChangeDataLoggingDataSetSource((unsigned char)Column, (unsigned char)SourceComboBox->SelectedIndex);
		DataLoggingColumnSourceChangedFlag[Column] = true;

		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging: " + DataSetName + " Source Changed To '" + RMH_Conversion_SystemStringToStdString(GlobalVariables::DataLoggingColumnSourceNames[Column]) + "' From The Next Sample.", _StatusMessageType_Normal);

	}
	else {

		DataLoggingColumnEnabled[Column] = EnableCheckBox->Checked;

		if (EnableCheckBox->Checked == true) { RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging: " + DataSetName + " Is Logged Again.", _StatusMessageType_Normal); }
		else { RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging: " + DataSetName + " Is Paused (NaN Is Logged In Its Column).", _StatusMessageType_Normal); }

	}

}

void RMH_ThermalViewer_StopDataLogging() {

	// Check the data logging status
	if (DataLoggingIsRunningFlag == true) {

		// Update the data logging is running flag
		DataLoggingIsRunningFlag = false;

		// Update the 2D plot data logging indicator string with timer - inactive state
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_SetDataLoggingLabelStateAndTimer(DataLoggingIsRunningFlag, DataLoggingDurationTimerMilliSec);

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging Session Has Stopped.", _StatusMessageType_Warning);

	}
	else {

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "No Data Logging Session Is Running...", _StatusMessageType_Normal);

	}
	
}

static void RMH_ThermalViewer_AskToSaveDataLoggingSession() {

	// Asks whether the session is saved. Yes: the user chooses the file name and the folder in a Save window and the temporary file is moved there. No: the data is kept in the graph cache.

	System::String^ FileName = GlobalVariables::DataLoggingSessionFileNameString;
	System::String^ TempFolder = GlobalVariables::DataLoggingSessionFolderString;

	// Nothing to do when there is no session file, or when it has already been saved / deleted
	if (FileName == nullptr || FileName->Length == 0 || TempFolder == nullptr) { return; }

	System::String^ TempPath = System::IO::Path::Combine(TempFolder, FileName);
	if (System::IO::File::Exists(TempPath) == false) { return; }

	// Already moved to the save path
	if (TempFolder->Equals(GlobalVariables::LoggingCSVDefaultPath)) { return; }

	// Already saved in a folder that the user chose: the session file is only asked about while it is in the temporary folder
	try {

		System::String^ SessionFolderFull = System::IO::Path::GetFullPath(TempFolder)->TrimEnd(gcnew cli::array<wchar_t>{ L'\\', L'/' });
		System::String^ TemporaryFolderFull = System::IO::Path::GetFullPath(RMH_ThermalViewer_GetDataLoggingTempFolder())->TrimEnd(gcnew cli::array<wchar_t>{ L'\\', L'/' });

		if (SessionFolderFull->Equals(TemporaryFolderFull, System::StringComparison::OrdinalIgnoreCase) == false) { return; }

	}
	catch (System::Exception^) {}

	// Already answered "No": the data is kept in the graph cache (see below), nothing to ask
	if (TempFolder->Equals(RMH_ThermalViewer_GetDataLoggingGraphCacheFolder(), System::StringComparison::OrdinalIgnoreCase)) { return; }

	System::Windows::Forms::DialogResult Answer = System::Windows::Forms::MessageBox::Show(
		"The data logging session has stopped.\n\nDo you want to save this data logging session?\n\nYes: you choose the file name and the folder in the next window.\n\nNo: the file is not saved. The graph keeps showing the data, and the data is still stored when you save an IRCAM session.",
		"Save Data Logging Session", System::Windows::Forms::MessageBoxButtons::YesNo, System::Windows::Forms::MessageBoxIcon::Question, System::Windows::Forms::MessageBoxDefaultButton::Button1);

	// Yes: the user chooses the file name and the folder (the window starts in the save folder with the name of the session file). When no file is chosen the user is asked again;
	// when the user does not want to choose one, the session is handled as answered No (the data is kept in the graph cache, nothing is lost).
	System::String^ ChosenPath = nullptr;

	if (Answer == System::Windows::Forms::DialogResult::Yes) {

		while (ChosenPath == nullptr) {

			System::Windows::Forms::SaveFileDialog^ SaveDialog = gcnew System::Windows::Forms::SaveFileDialog();
			SaveDialog->Title = "Save Data Logging Session";
			SaveDialog->Filter = "Log file (*.csv)|*.csv|Log file (*.txt)|*.txt";
			SaveDialog->FilterIndex = FileName->EndsWith(".csv", System::StringComparison::OrdinalIgnoreCase) ? 1 : 2;
			SaveDialog->AddExtension = true;
			SaveDialog->OverwritePrompt = true;
			SaveDialog->FileName = System::IO::Path::GetFileNameWithoutExtension(FileName);

			if (GlobalVariables::LoggingCSVDefaultPath != nullptr && System::IO::Directory::Exists(GlobalVariables::LoggingCSVDefaultPath)) { SaveDialog->InitialDirectory = GlobalVariables::LoggingCSVDefaultPath; }

			if (SaveDialog->ShowDialog() == System::Windows::Forms::DialogResult::OK) { ChosenPath = SaveDialog->FileName; }
			else {

				System::Windows::Forms::DialogResult Again = System::Windows::Forms::MessageBox::Show(
					"No file was chosen, so the session is not saved yet.\n\nDo you want to choose a file?\n\nYes: choose a file\nNo: do not save (the graph keeps showing the data, and the data is still stored when you save an IRCAM session)",
					"Save Data Logging Session", System::Windows::Forms::MessageBoxButtons::YesNo, System::Windows::Forms::MessageBoxIcon::Question, System::Windows::Forms::MessageBoxDefaultButton::Button1);

				if (Again != System::Windows::Forms::DialogResult::Yes) { break; }

			}

		}

	}

	if (ChosenPath != nullptr) {

		try {

			System::String^ SavedFolder = System::IO::Path::GetDirectoryName(ChosenPath);
			System::String^ SavedFileName = System::IO::Path::GetFileName(ChosenPath);
			System::String^ SavedPath = ChosenPath;

			if (SavedFolder != nullptr && SavedFolder->Length > 0) { System::IO::Directory::CreateDirectory(SavedFolder); }

			// Copy and delete (works across drives)
			System::IO::File::Copy(TempPath, SavedPath, true);
			System::IO::File::Delete(TempPath);

			// The saved file gets the markers, cursors, zoom, title, notes and hidden lines of the Data Log graph ("#graph." lines, as Save Log File writes them), so Open Log File
			// shows the graph as it was when the session was stopped. The session itself is saved at this point: when this fails the file is kept as it is and a warning is shown.
			if (GlobalVariables::DataLoggingGraphStateWriter != nullptr) {

				try { GlobalVariables::DataLoggingGraphStateWriter->Invoke(SavedPath); }
				catch (System::Exception^ GraphStateError) {

					RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging Session Was Saved, But The Graph Markers, Cursors And Zoom Could Not Be Added To The File: " + RMH_Conversion_SystemStringToStdString(GraphStateError->Message), _StatusMessageType_Warning);

				}

			}

			// From now on the session file is the saved file (with the name and in the folder that the user chose)
			GlobalVariables::DataLoggingSessionFolderString = SavedFolder;
			GlobalVariables::DataLoggingSessionFileNameString = SavedFileName;

			RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging Session Was Saved: " + RMH_Conversion_SystemStringToStdString(SavedPath), _StatusMessageType_Success);

		}
		catch (System::Exception^ Ex) {

			// The temporary file is kept so no data is lost
			System::Windows::Forms::MessageBox::Show("The data logging session could not be saved:\n" + Ex->Message + "\n\nThe data is kept in the temporary file:\n" + TempPath,
				"Save Data Logging Session", System::Windows::Forms::MessageBoxButtons::OK, System::Windows::Forms::MessageBoxIcon::Error);

			RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging Session Could Not Be Saved!", _StatusMessageType_Warning);

		}

	}
	else {

		// The file is not saved, but the graph of the Data Log window still shows its data. The data is moved to the graph cache (a sub folder that crash recovery
		// does not look in) and the window follows it there, so an IRCAM session that is saved while the graph shows the data holds the data as well.
		bool Kept = false;

		try {

			RMH_ThermalViewer_ClearDataLoggingGraphCache();

			System::String^ CacheFolder = RMH_ThermalViewer_GetDataLoggingGraphCacheFolder();
			System::IO::Directory::CreateDirectory(CacheFolder);

			System::String^ CachePath = System::IO::Path::Combine(CacheFolder, FileName);
			System::IO::File::Copy(TempPath, CachePath, true);

			// The graph starts again when it follows the file to the cache folder (it clears the markers and cursors). The cached file gets the markers, cursors, zoom, title,
			// notes and hidden lines of the graph ("#graph." lines, as Save Log File writes them), so the graph shows the same state again when it has read the file.
			if (GlobalVariables::DataLoggingGraphStateWriter != nullptr) {

				try { GlobalVariables::DataLoggingGraphStateWriter->Invoke(CachePath); }
				catch (System::Exception^ GraphStateError) {

					RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "The Graph Markers, Cursors And Zoom Could Not Be Kept: " + RMH_Conversion_SystemStringToStdString(GraphStateError->Message), _StatusMessageType_Warning);

				}

			}

			System::IO::File::Delete(TempPath);

			GlobalVariables::DataLoggingSessionFolderString = CacheFolder;
			Kept = true;

		}
		catch (System::Exception^) {}

		if (Kept == false) {

			try { System::IO::File::Delete(TempPath); }
			catch (System::Exception^) {}

		}

		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Data Logging Session Was Not Saved (The Graph Keeps The Data For An IRCAM Session).", _StatusMessageType_Normal);

	}

}

bool RMH_ThermalViewer_GraphCacheFileIsNotSaved(System::String^ FilePath) {

	// True when the file is the data of a data logging session that was answered No and that was not saved with Save Log File afterwards. When it was saved and the saved
	// file is still there, the data is not lost when the graph shows another log file, so nothing has to be asked.
	if (RMH_ThermalViewer_FileIsInDataLoggingGraphCache(FilePath) == false) { return false; }

	return (RMH_ThermalViewer_GetSavedCopyOfGraphCacheFile(FilePath) == nullptr);

}

void RMH_ThermalViewer_MarkGraphCacheFileSaved(System::String^ CacheFilePath, System::String^ SavedFilePath) {

	// Called by Save Log File after it saved the data of the cache file to SavedFilePath
	if (CacheFilePath == nullptr || SavedFilePath == nullptr || RMH_ThermalViewer_FileIsInDataLoggingGraphCache(CacheFilePath) == false) { return; }

	GlobalVariables::DataLoggingSavedCacheFilePath = CacheFilePath;
	GlobalVariables::DataLoggingSavedCacheCopyPath = SavedFilePath;

}

System::String^ RMH_ThermalViewer_GetSavedCopyOfGraphCacheFile(System::String^ CacheFilePath) {

	// The file that Save Log File saved the data of this cache file to, nullptr when it was not saved (or the saved file is not there any more)
	if (CacheFilePath == nullptr || GlobalVariables::DataLoggingSavedCacheFilePath == nullptr || GlobalVariables::DataLoggingSavedCacheCopyPath == nullptr) { return nullptr; }

	try {

		if (System::IO::Path::GetFullPath(CacheFilePath)->Equals(System::IO::Path::GetFullPath(GlobalVariables::DataLoggingSavedCacheFilePath), System::StringComparison::OrdinalIgnoreCase) == false) { return nullptr; }
		if (System::IO::File::Exists(GlobalVariables::DataLoggingSavedCacheCopyPath) == false) { return nullptr; }

		return GlobalVariables::DataLoggingSavedCacheCopyPath;

	}
	catch (System::Exception^) {}

	return nullptr;

}

bool RMH_ThermalViewer_FileIsInDataLoggingGraphCache(System::String^ FilePath) {

	// True when the file is the data of a data logging session that was not saved (kept in the graph cache for the graph and for the IRCAM session files)
	if (FilePath == nullptr || FilePath->Length == 0) { return false; }

	try {

		System::String^ FileFolder = System::IO::Path::GetFullPath(System::IO::Path::GetDirectoryName(FilePath))->TrimEnd(gcnew cli::array<wchar_t>{ L'\\', L'/' });
		System::String^ CacheFolder = System::IO::Path::GetFullPath(RMH_ThermalViewer_GetDataLoggingGraphCacheFolder())->TrimEnd(gcnew cli::array<wchar_t>{ L'\\', L'/' });

		return FileFolder->Equals(CacheFolder, System::StringComparison::OrdinalIgnoreCase);

	}
	catch (System::Exception^) {}

	return false;

}

void RMH_ThermalViewer_FinishDataLoggingSession() {

	// This routine is called (on the GUI thread) when the data logging thread has finished - manual stop, alarm / trigger stop or end of the session duration.
	// It asks whether the session is saved (Yes: the temporary file is moved to the default save path, No: it is deleted) and then releases the lock of the
	// session file (the session file is then either saved, deleted or - when saving failed - kept for crash recovery at the next start-up).
	RMH_ThermalViewer_AskToSaveDataLoggingSession();

	RMH_ThermalViewer_ReleaseDataLoggingSessionLock();

}

bool RMH_ThermalViewer_CheckForUnsavedDataLoggingSessions(System::Windows::Forms::IWin32Window^ OwnerWindow, System::String^% OpenFilePath, System::String^% OpenDelimiter) {

	// This routine is called once at start-up (MainGUI_Shown). A data logging session is written to a temporary file while it runs; after a crash, a power loss or a
	// killed process the save / delete question is never asked and the file stays in the temporary folder. The routine
	//   - skips session files that another running instance of the program is logging to (lock file held open, see RMH_ThermalViewer_AcquireDataLoggingSessionLock)
	//   - deletes session files without a sample (only the header line, or empty) - there is nothing to recover in them
	//   - shows the "Unsaved Data Logging Sessions Found" window for the other files (newest first): Save, Open, Delete or Decide Later
	// It never stops the start-up: an error only gives a status message. Returns true when the user chose to open a file in the Data Log window.

	OpenFilePath = nullptr;
	OpenDelimiter = nullptr;

	// The graph cache of the last run is not needed any more
	RMH_ThermalViewer_ClearDataLoggingGraphCache();

	try {

		System::String^ TempFolder = RMH_ThermalViewer_GetDataLoggingTempFolder();

		if (System::IO::Directory::Exists(TempFolder) == false) { return false; }

		// The default save path is the temporary folder itself: the files in it are saved sessions (see RMH_ThermalViewer_AskToSaveDataLoggingSession), not unsaved ones
		if (GlobalVariables::LoggingCSVDefaultPath != nullptr) {

			System::String^ SaveFolderFull = System::IO::Path::GetFullPath(GlobalVariables::LoggingCSVDefaultPath)->TrimEnd(gcnew cli::array<wchar_t>{ L'\\', L'/' });
			System::String^ TempFolderFull = System::IO::Path::GetFullPath(TempFolder)->TrimEnd(gcnew cli::array<wchar_t>{ L'\\', L'/' });

			if (SaveFolderFull->Equals(TempFolderFull, System::StringComparison::OrdinalIgnoreCase)) { return false; }

		}

		System::Collections::Generic::List<IRCAMThermalViewer::RecoveredSessionInfo^>^ Sessions = gcnew System::Collections::Generic::List<IRCAMThermalViewer::RecoveredSessionInfo^>();
		int EmptyDeletedCount = 0;

		// Look at every session file in the folder
		cli::array<System::String^>^ SessionFiles = System::IO::Directory::GetFiles(TempFolder, "DataLogSession_*.txt");

		for (int i = 0; i < SessionFiles->Length; i++) {

			System::String^ FilePath = SessionFiles[i];

			// Only ".txt" files (a search pattern with a 3 character extension can also find longer extensions)
			if (FilePath->EndsWith(".txt", System::StringComparison::OrdinalIgnoreCase) == false) { continue; }

			// Another running instance of the program is logging to this file
			if (RMH_ThermalViewer_SessionFileIsInUse(FilePath) == true) { continue; }

			IRCAMThermalViewer::RecoveredSessionInfo^ Info = IRCAMThermalViewer::RecoveredSessionInfo::Analyse(FilePath, GlobalVariables::DataLoggingCSVDelimiterString);

			// A file that was read, and has no sample: nothing to recover
			if (Info->ReadFailed == false && Info->SampleCount == 0) {

				try {

					System::IO::File::Delete(FilePath);
					System::IO::File::Delete(FilePath + ".lock");
					EmptyDeletedCount = EmptyDeletedCount + 1;

				}
				catch (System::Exception^) {}

				continue;

			}

			// Newest file first
			int Position = 0;
			while (Position < Sessions->Count && System::DateTime::Compare(Sessions[Position]->LastWriteTime, Info->LastWriteTime) >= 0) { Position = Position + 1; }
			Sessions->Insert(Position, Info);

		}

		// Lock files of sessions that do not exist any more (a power loss, or a file that was deleted by hand)
		cli::array<System::String^>^ LockFiles = System::IO::Directory::GetFiles(TempFolder, "DataLogSession_*.lock");

		for (int i = 0; i < LockFiles->Length; i++) {

			System::String^ LockPath = LockFiles[i];

			if (LockPath->EndsWith(".txt.lock", System::StringComparison::OrdinalIgnoreCase) == false) { continue; }

			System::String^ SessionPath = LockPath->Substring(0, LockPath->Length - 5);

			if (System::IO::File::Exists(SessionPath) == false && RMH_ThermalViewer_SessionFileIsInUse(SessionPath) == false) {

				try { System::IO::File::Delete(LockPath); }
				catch (System::Exception^) {}

			}

		}

		if (EmptyDeletedCount > 0) {

			RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Removed " + std::to_string(EmptyDeletedCount) + " Unsaved Data Logging Session File(s) Without Samples.", _StatusMessageType_Normal);

		}

		if (Sessions->Count == 0) { return false; }

		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Found " + std::to_string(Sessions->Count) + " Unsaved Data Logging Session File(s) From A Previous Run (Crash Recovery).", _StatusMessageType_Warning);

		// The window: Save, Open, Delete or Decide Later
		IRCAMThermalViewer::CrashRecoveryDialog^ Dialog = gcnew IRCAMThermalViewer::CrashRecoveryDialog(Sessions, GlobalVariables::LoggingCSVDefaultPath);
		Dialog->ShowDialog(OwnerWindow);

		if (Dialog->SessionToOpen != nullptr) {

			OpenFilePath = Dialog->SessionToOpen->FullPath;
			OpenDelimiter = Dialog->SessionToOpen->Delimiter;

		}

		delete Dialog;

		return (OpenFilePath != nullptr);

	}
	catch (System::Exception^ Ex) {

		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Crash Recovery Check Of The Data Logging Session Files Failed: " + RMH_Conversion_SystemStringToStdString(Ex->Message), _StatusMessageType_Warning);

		return false;

	}

}

void RMH_ThermalViewer_UpdateDataLoggingCSVDataDelimiter() {

	// This routine updates which data delimiter is used when saving a data logging CSV file

	// Read the temporary array data and sort the kernel array
	unsigned char DataDelimiterIndex = 0;

	// Read the selected data delimiter from the associated ComboBox
	DataDelimiterIndex = GlobalVariables::GlobalDataLoggingCSVDelimiterCombiBox->SelectedIndex;

	// Store and update the CSV data delimiter read in the global variable
	SelectedDataLoggingCSVDataDelimiterIndex = DataDelimiterIndex;

	// Which delimiter index has been selected
	switch (SelectedDataLoggingCSVDataDelimiterIndex) {

		// Update the associated global delimiter string
		case _DataLoggingDelimiterIndex_Comma:		GlobalVariables::DataLoggingCSVDelimiterString = ",";  break;
		case _DataLoggingDelimiterIndex_Semicolon:	GlobalVariables::DataLoggingCSVDelimiterString = ";";  break;
		case _DataLoggingDelimiterIndex_Colon:		GlobalVariables::DataLoggingCSVDelimiterString = ":";  break;
		case _DataLoggingDelimiterIndex_Space:		GlobalVariables::DataLoggingCSVDelimiterString = " ";  break;
		case _DataLoggingDelimiterIndex_Tab:		GlobalVariables::DataLoggingCSVDelimiterString = "\t"; break;

	}

}

// Returns the live value, or the last good value while a camera calibration is running (LastGood is only updated when not calibrating)
static double RMH_FreezeValueDuringCalibration(double* Source, double* LastGood) {

	if (RMH_IsCalibrationFreezeActive() == false || _isnan(*LastGood)) { *LastGood = *Source; }

	return *LastGood;

}

// Called by the video thread for every processed frame, right after the maximum, minimum, center and average temperatures were read.
// It decides when the hold of the values after a shutter calibration ends: not after a fixed time, but when the camera frames look normal again.
// While no calibration runs it only remembers how wide the temperature range of a normal frame is. After a calibration (settling) a frame counts as
// normal when its maximum, minimum, center and average temperature are close to those of the previous new frame (not in the middle of the shutter
// moving) and, when the scene before the calibration was not flat, its spread (maximum - minimum) is still most of what it was (a closed shutter gives a
// flat image). The hold ends when _CalibrationFreezeStableFrames new frames in a row are normal, but never before _CalibrationFreezeSettleTimeMs and
// never after _CalibrationFreezeMaxSettleTimeMs. The result is only stored here (the information area belongs to the user interface thread, see
// RMH_ThermalViewer_ReportCalibrationHold).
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

void RMH_ThermalViewer_ReportCalibrationHold() {

	// Writes the result of the last calibration hold to the information area. Called by the user interface thread (the video thread only stores the result)
	if (CalibrationReportPendingFlag == false) { return; }

	CalibrationReportPendingFlag = false;

	int HoldMilliSec = CalibrationReportHoldMs;

	// What the check saw while it waited (explains a long hold): frames checked, frames that jumped, frames that looked flat, and the longest time without a checked frame
	std::string Details = std::to_string(CalibrationReportFramesChecked) + " Frames Checked, " + std::to_string(CalibrationReportFramesNotStable) + " Not Stable, " +
		std::to_string(CalibrationReportFramesFlat) + " Flat, Longest Gap Between Frames " + std::to_string(CalibrationReportLongestGapMs) + " ms";

	if (CalibrationReportTimedOutFlag == true) {

		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Calibration Hold Reached The Time Limit (Values Released " + std::to_string(_CalibrationFreezeMaxSettleTimeMs) + " ms After The Calibration, Checked At " + std::to_string(HoldMilliSec) + " ms): " + Details + ".", _StatusMessageType_Warning);

	}
	else {

		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Calibration Hold Released " + std::to_string(HoldMilliSec) + " ms After The Calibration (" + std::to_string(CalibrationReportStableFrames) + " Normal Frames In A Row): " + Details + ".", _StatusMessageType_Normal);

	}

}

static void RMH_ThermalViewer_DataLoggingSampleLoop() {

	// This routine is the sample loop of the data logging thread (called by RMH_ThermalViewer_DataLoggingThreadProcess)

	// Read the temporary array data and sort the kernel array
	unsigned long NumberOfSampels = 0;

	// Last good value of every data set - logged instead of the live value while the camera is calibrating
	double DataLoggingLastGoodValues[_2DPlotMaxNumberOfDataSets];
	for (unsigned int i = 0; i < _2DPlotMaxNumberOfDataSets; i++) { DataLoggingLastGoodValues[i] = std::numeric_limits<double>::quiet_NaN(); }

	// Real clock of the session. All times of the data logging (the wait for the next sample, the time stamp of a sample and the end of the session) are
	// measured with this stopwatch. Before, the time was the sum of the requested sleep times: Thread::Sleep(40) really takes about 47 ms (the Windows timer
	// resolution is about 15.6 ms), so the samples came at about 24 Hz instead of 25 Hz, and the time stamps (and with them the time axis of the graph) were
	// about 3.6 % shorter than the real time.
	System::Diagnostics::Stopwatch^ SessionClock = System::Diagnostics::Stopwatch::StartNew();

	// The ideal time [ms] of the previous sample: the next sample is due one interval after it. A wait that was a little too long (up to the timer resolution)
	// does not move the next sample, so the average sample rate is exactly the set rate
	double PreviousSampleDueMilliSec = 0.0;

	// Execute the thread process loop if data logging is active 
	while (DataLoggingIsRunningFlag == true) {

		// Wait until the next sample is due (slept in short steps so a stop request is handled quickly).
		// The interval is read again in every step, so a changed interval is used at once
		double SampleDueMilliSec = PreviousSampleDueMilliSec + (double)DataLoggingIntervalMilliSec;

		while (DataLoggingIsRunningFlag == true) {

			SampleDueMilliSec = PreviousSampleDueMilliSec + (double)DataLoggingIntervalMilliSec;

			double RemainingMilliSec = SampleDueMilliSec - SessionClock->Elapsed.TotalMilliseconds;

			// The sample is due
			if (RemainingMilliSec < 1.0) { break; }

			int SleepMilliSec = (int)RemainingMilliSec;
			if (SleepMilliSec > 50) { SleepMilliSec = 50; }

			System::Threading::Thread::Sleep(SleepMilliSec);

		}

		// The session was stopped while waiting - no more samples are written
		if (DataLoggingIsRunningFlag == false) { break; }

		// Update the data logging duration counter variable: the real time since the start of the session at the moment of this sample (ms, rounded)
		double SampleTimeMilliSec = SessionClock->Elapsed.TotalMilliseconds;
		DataLoggingDurationTimerMilliSec = (unsigned long)(SampleTimeMilliSec + 0.5);

		// The next sample is due one interval after the ideal time of this sample. When this sample came more than one interval late (the PC was busy, or the
		// interval was made shorter during a long wait) the schedule starts again from now, so no burst of samples follows to catch up
		PreviousSampleDueMilliSec = SampleDueMilliSec;
		if (SampleTimeMilliSec - PreviousSampleDueMilliSec > (double)DataLoggingIntervalMilliSec) { PreviousSampleDueMilliSec = SampleTimeMilliSec; }

		// Update the 2D plot data logging indicator string with timer
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_SetDataLoggingLabelStateAndTimer(DataLoggingIsRunningFlag, DataLoggingDurationTimerMilliSec);

		// The number of data logging columns can grow while the session runs (a plot data set that is enabled) - read it once per sample
		unsigned int ActiveSets = DataLoggingNumberOfActiveSets;

		// Load the data logging source data into the data array
		for (unsigned int i = 0; i < ActiveSets; i++) {

			// The source of this column was changed while the session runs: write a note line (#column=name) for the Data Log window, and do not reuse the last value of the old source
			if (DataLoggingColumnSourceChangedFlag[i] == true) {

				DataLoggingColumnSourceChangedFlag[i] = false;
				DataLoggingLastGoodValues[i] = std::numeric_limits<double>::quiet_NaN();

				System::String^ NewName = GlobalVariables::DataLoggingColumnSourceNames[i];
				std::vector<std::string> NoteLine = { "#" + std::to_string(i + 2) + "=" + RMH_Conversion_SystemStringToStdString(NewName) };

				RMH_Winforms_WriteHeaderStringsToCSVFile(RMH_Conversion_SystemStringToStdString(GlobalVariables::DataLoggingSessionFolderString),
					RMH_Conversion_SystemStringToStdString(GlobalVariables::DataLoggingSessionFileNameString), NoteLine, 1, GlobalVariables::DataLoggingCSVDelimiterString);

			}

			// Load the data into the source data array (a plot data set that is unchecked while the session runs logs NaN - the column stays in the file)
			if (DataLoggingColumnEnabled[i] == true) {

				DataLoggingSourceDataArray[i] = RMH_FreezeValueDuringCalibration(RMH_ThermalViewer_GetDataLoggingSourcePointerFromIndex(i), &DataLoggingLastGoodValues[i]);

			}
			else {

				DataLoggingSourceDataArray[i] = std::numeric_limits<double>::quiet_NaN();

			}

		}

		// Increment the sample counter variable
		NumberOfSampels = NumberOfSampels + 1;

		// If the data logging session has reached its set end
		// (a sample is written when its ideal time is not later than the set duration, so a 1:06:00 session at 0.04 s has exactly 99000 samples)
		if (SampleDueMilliSec > (double)DataLoggingSessionDurationMilliSec + 0.5) {

			// Update the data logging is running flag
			DataLoggingIsRunningFlag = false;

			// Update the 2D plot data logging indicator string with timer - inactive state
			GlobalVariables::OpenGL2DPlot->RMH_OpenGL_SetDataLoggingLabelStateAndTimer(DataLoggingIsRunningFlag, DataLoggingDurationTimerMilliSec);

			// Break the while loop
			break;

		}

		// Write the data to the generated CSV file
		RMH_Winforms_WriteDataArrayToCSVFile(RMH_Conversion_SystemStringToStdString(GlobalVariables::DataLoggingSessionFolderString),
			RMH_Conversion_SystemStringToStdString(GlobalVariables::DataLoggingSessionFileNameString),
			RMH_Conversion_SystemStringToStdString(NumberOfSampels.ToString()),
			RMH_Conversion_SystemStringToStdString(DataLoggingDurationTimerMilliSec.ToString()),
			&DataLoggingSourceDataArray[0], ActiveSets, GlobalVariables::DataLoggingCSVDelimiterString);

	}

}

void RMH_ThermalViewer_DataLoggingThreadProcess() {

	// This routine is the associated data logging processor thread

	// The PC is not allowed to go to sleep because of inactivity while the session runs (the display can still turn off, only the system sleep is held back).
	// A sleep that the user starts (Start menu, laptop lid, power button) is not prevented. The setting belongs to the calling thread, and the thread of a
	// BackgroundWorker is reused afterwards, so it is always released again when the session ends - also after a stop request or an error.
	SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED);

	try {

		RMH_ThermalViewer_DataLoggingSampleLoop();

	}
	finally {

		SetThreadExecutionState(ES_CONTINUOUS);

	}

}

// ------------------------ Temperature Alarm Handling Routines ------------------------ //

void RMH_ThermalViewer_SetTempAlarmDataSourcePointer(double** TempAlarmSourcePointer, unsigned char AlarmDataSource) {

	// This routine sets a selected temperature alarm data source pointer

	// Which alarm data source is selected
	switch (AlarmDataSource) {

		// Set the alarm data source pointer
		case _TempAlarmDataSource_MaximumTemp:			*TempAlarmSourcePointer = &MaximumTemperature;				break;
		case _TempAlarmDataSource_MinimumTemp:			*TempAlarmSourcePointer = &MinimumTemperature;				break;
		case _TempAlarmDataSource_AverageTemp:			*TempAlarmSourcePointer = &AverageTemperature;				break;
		case _TempAlarmDataSource_CenterTemp:			*TempAlarmSourcePointer = &CenterTemperature;				break;
		case _TempAlarmDataSource_TempPoint1:			*TempAlarmSourcePointer = &TempMeasurementValues[0];		break;
		case _TempAlarmDataSource_TempPoint2:			*TempAlarmSourcePointer = &TempMeasurementValues[1];		break;
		case _TempAlarmDataSource_TempPoint3:			*TempAlarmSourcePointer = &TempMeasurementValues[2];		break;
		case _TempAlarmDataSource_TempPoint4:			*TempAlarmSourcePointer = &TempMeasurementValues[3];		break;
		case _TempAlarmDataSource_TempPoint5:			*TempAlarmSourcePointer = &TempMeasurementValues[4];		break;
		case _TempAlarmDataSource_TempPoint6:			*TempAlarmSourcePointer = &TempMeasurementValues[5];		break;
		case _TempAlarmDataSource_TempPoint7:			*TempAlarmSourcePointer = &TempMeasurementValues[6];		break;
		case _TempAlarmDataSource_TempPoint8:			*TempAlarmSourcePointer = &TempMeasurementValues[7];		break;
		case _TempAlarmDataSource_TempPoint9:			*TempAlarmSourcePointer = &TempMeasurementValues[8];		break;
		case _TempAlarmDataSource_TempPoint10:			*TempAlarmSourcePointer = &TempMeasurementValues[9];		break;
		case _TempAlarmDataSource_Line1MaxTemp:			*TempAlarmSourcePointer = &TempLinesMaxTempValues[0];		break;
		case _TempAlarmDataSource_Line1MinTemp:			*TempAlarmSourcePointer = &TempLinesMinTempValues[0];		break;
		case _TempAlarmDataSource_Line2MaxTemp:			*TempAlarmSourcePointer = &TempLinesMaxTempValues[1];		break;
		case _TempAlarmDataSource_Line2MinTemp:			*TempAlarmSourcePointer = &TempLinesMinTempValues[1];		break;
		case _TempAlarmDataSource_Line3MaxTemp:			*TempAlarmSourcePointer = &TempLinesMaxTempValues[2];		break;
		case _TempAlarmDataSource_Line3MinTemp:			*TempAlarmSourcePointer = &TempLinesMinTempValues[2];		break;
		case _TempAlarmDataSource_Line4MaxTemp:			*TempAlarmSourcePointer = &TempLinesMaxTempValues[3];		break;
		case _TempAlarmDataSource_Line4MinTemp:			*TempAlarmSourcePointer = &TempLinesMinTempValues[3];		break;
		case _TempAlarmDataSource_Line5MaxTemp:			*TempAlarmSourcePointer = &TempLinesMaxTempValues[4];		break;
		case _TempAlarmDataSource_Line5MinTemp:			*TempAlarmSourcePointer = &TempLinesMinTempValues[4];		break;
		case _TempAlarmDataSource_ROI1MaxTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[0].MaxValue;	break;
		case _TempAlarmDataSource_ROI1MinTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[0].MinValue;	break;
		case _TempAlarmDataSource_ROI2MaxTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[1].MaxValue;	break;
		case _TempAlarmDataSource_ROI2MinTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[1].MinValue;	break;
		case _TempAlarmDataSource_ROI3MaxTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[2].MaxValue;	break;
		case _TempAlarmDataSource_ROI3MinTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[2].MinValue;	break;
		case _TempAlarmDataSource_ROI4MaxTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[3].MaxValue;	break;
		case _TempAlarmDataSource_ROI4MinTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[3].MinValue;	break;
		case _TempAlarmDataSource_ROI5MaxTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[4].MaxValue;	break;
		case _TempAlarmDataSource_ROI5MinTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[4].MinValue;	break;
		case _TempAlarmDataSource_ROI6MaxTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[5].MaxValue;	break;
		case _TempAlarmDataSource_ROI6MinTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[5].MinValue;	break;
		case _TempAlarmDataSource_ROI7MaxTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[6].MaxValue;	break;
		case _TempAlarmDataSource_ROI7MinTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[6].MinValue;	break;
		case _TempAlarmDataSource_ROI8MaxTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[7].MaxValue;	break;
		case _TempAlarmDataSource_ROI8MinTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[7].MinValue;	break;
		case _TempAlarmDataSource_ROI9MaxTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[8].MaxValue;	break;
		case _TempAlarmDataSource_ROI9MinTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[8].MinValue;	break;
		case _TempAlarmDataSource_ROI10MaxTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[9].MaxValue;	break;
		case _TempAlarmDataSource_ROI10MinTemp:			*TempAlarmSourcePointer = &ROIAreaPixelValues[9].MinValue;	break;
		case _TempAlarmDataSource_MousePositionTemp:    *TempAlarmSourcePointer = &CursorTemperature;				break;

	}

}

void RMH_ThermalViewer_ChangeTemperatureAlarmDataSource(System::Object^ sender) {

	// This routine sets a temperature alarm pointer to a selected data source

	// Cast the sender object as a WinForms ComboBox object
	System::Windows::Forms::ComboBox^ ComboBox = (System::Windows::Forms::ComboBox^)sender;

	// Read the identification tag of the form ComboBox object
	unsigned char ComboBoxTag = Convert::ToInt16(ComboBox->Tag);

	// Selection of the temp alarm data source
	switch (ComboBoxTag) {

		// Set the temperature alarm data to the given data source
		case _TemperatureAlarm_1:  RMH_ThermalViewer_SetTempAlarmDataSourcePointer(&TempAlarm1DataSourcePointer, ComboBox->SelectedIndex);  break;
		case _TemperatureAlarm_2:  RMH_ThermalViewer_SetTempAlarmDataSourcePointer(&TempAlarm2DataSourcePointer, ComboBox->SelectedIndex);  break;
		case _TemperatureAlarm_3:  RMH_ThermalViewer_SetTempAlarmDataSourcePointer(&TempAlarm3DataSourcePointer, ComboBox->SelectedIndex);  break;
		case _TemperatureAlarm_4:  RMH_ThermalViewer_SetTempAlarmDataSourcePointer(&TempAlarm4DataSourcePointer, ComboBox->SelectedIndex);  break;
		case _TemperatureAlarm_5:  RMH_ThermalViewer_SetTempAlarmDataSourcePointer(&TempAlarm5DataSourcePointer, ComboBox->SelectedIndex);  break;

	}

	// Reset the status label string and color of the temperature alarm
	GlobalVariables::TempAlarmsStatusLabels[ComboBoxTag]->Text = "Normal";
	GlobalVariables::TempAlarmsStatusLabels[ComboBoxTag]->ForeColor = System::Drawing::Color::White;

	// Reset the trigger status of the temperature alarm
	AlarmsTriggerStatusArray[ComboBoxTag] = false;

}

void RMH_ThermalViewer_ChangeTempAlarmConfigType(System::Object^ sender) {

	// This routine sets the type of the temperature alarm

	// Cast the sender object as a WinForms ComboBox object
	System::Windows::Forms::ComboBox^ ComboBox = (System::Windows::Forms::ComboBox^)sender;

	// Read the identification tag of the form ComboBox object
	unsigned char ComboBoxTag = Convert::ToInt16(ComboBox->Tag);

	// Set the temperature alarm trigger type
	TempAlarmsConfigType[ComboBoxTag] = ComboBox->SelectedIndex;

	// Reset the status label string and color of the temperature alarm
	GlobalVariables::TempAlarmsStatusLabels[ComboBoxTag]->Text = "Normal";
	GlobalVariables::TempAlarmsStatusLabels[ComboBoxTag]->ForeColor = System::Drawing::Color::White;

	// Reset the trigger status of the temperature alarm
	AlarmsTriggerStatusArray[ComboBoxTag] = false;

}

void RMH_ThermalViewer_ChangeTempAlarmLowTempSetPoint(System::Object^ sender) {

	// This routine sets the low temperature value of a selected temperature alarm

	// Cast the sender object as a WinForms UpDown object
	System::Windows::Forms::NumericUpDown^ SenderUpDown = (System::Windows::Forms::NumericUpDown^)sender;

	// Read the identification tag of the form UpDown object
	unsigned char SenderUpDownTag = Convert::ToInt16(SenderUpDown->Tag);

	// Write the configured temperature alarm low value to the global array
	TempAlarmsLowTempValues[SenderUpDownTag] = (float)SenderUpDown->Value;

	// Reset the status label string and color of the temperature alarm
	GlobalVariables::TempAlarmsStatusLabels[SenderUpDownTag]->Text = "Normal";
	GlobalVariables::TempAlarmsStatusLabels[SenderUpDownTag]->ForeColor = System::Drawing::Color::White;

	// Reset the trigger status of the temperature alarm
	AlarmsTriggerStatusArray[SenderUpDownTag] = false;

}

void RMH_ThermalViewer_ChangeTempAlarmHighTempSetPoint(System::Object^ sender) {

	// This routine sets the high temperature value of a selected temperature alarm

	// Cast the sender object as a WinForms UpDown object
	System::Windows::Forms::NumericUpDown^ SenderUpDown = (System::Windows::Forms::NumericUpDown^)sender;

	// Read the identification tag of the form UpDown object
	unsigned char SenderUpDownTag = Convert::ToInt16(SenderUpDown->Tag);

	// Write the configured temperature alarm high value to the global array
	TempAlarmsHighTempValues[SenderUpDownTag] = (float)SenderUpDown->Value;

	// Reset the status label string and color of the temperature alarm
	GlobalVariables::TempAlarmsStatusLabels[SenderUpDownTag]->Text = "Normal";
	GlobalVariables::TempAlarmsStatusLabels[SenderUpDownTag]->ForeColor = System::Drawing::Color::White;

	// Reset the trigger status of the temperature alarm
	AlarmsTriggerStatusArray[SenderUpDownTag] = false;

}

void RMH_ThermalViewer_ChangeTempAlarmTriggerAction(System::Object^ sender) {

	// This routine sets the trigger action of the selected temperature alarm

	// Cast the sender object as a WinForms ComboBox object
	System::Windows::Forms::ComboBox^ ComboBox = (System::Windows::Forms::ComboBox^)sender;

	// Read the identification tag of the form ComboBox object
	unsigned char ComboBoxTag = Convert::ToInt16(ComboBox->Tag);

	// Write the configured temperature alarm high value to the global array
	TempAlarmsTriggerAction[ComboBoxTag] = ComboBox->SelectedIndex;

	// Reset the status label string and color of the temperature alarm
	GlobalVariables::TempAlarmsStatusLabels[ComboBoxTag]->Text = "Normal";
	GlobalVariables::TempAlarmsStatusLabels[ComboBoxTag]->ForeColor = System::Drawing::Color::White;

	// Reset the trigger status of the temperature alarm
	AlarmsTriggerStatusArray[ComboBoxTag] = false;

}

void RMH_ThermalViewer_EnableTemperatureAlarm(System::Object^ sender) {

	// This routine enables or disables a selected temperature alarm

	// Cast the sender object as a WinForms CheckBox object
	System::Windows::Forms::CheckBox^ CheckBox = (System::Windows::Forms::CheckBox^)sender;

	// Read the identification tag of the form CheckBox object
	unsigned char CheckBoxTag = Convert::ToInt16(CheckBox->Tag);

	// Update the enabled state of the temperature alarm
	EnabledTempAlarmsArray[CheckBoxTag] = (bool)CheckBox->Checked;

	// Reset the status label string and color of the temperature alarm
	GlobalVariables::TempAlarmsStatusLabels[CheckBoxTag]->Text = "Normal";
	GlobalVariables::TempAlarmsStatusLabels[CheckBoxTag]->ForeColor = System::Drawing::Color::White;

	// Reset the trigger status of the temperature alarm
	AlarmsTriggerStatusArray[CheckBoxTag] = false;

}

void RMH_ThermalViewer_UpdateTempAlarmsStatusLabels() {

	// This routine updates the status label of the temperature alarm depending on the triggered state

	// Loop up to and including the maximum number of active temperature alarms
	for (unsigned int i = 0; i < _MaxNumberOfConfigurableTempAlarms; i++) {

		// Is the selected temperature alarm enabled
		if (EnabledTempAlarmsArray[i] == true) {

			// Check whether the selected temperature alarm has been triggered
			if (AlarmsTriggerStatusArray[i] == true) {

				// Update the status label string and color of the temperature alarm
				GlobalVariables::TempAlarmsStatusLabels[i]->Text = "Triggered!";
				GlobalVariables::TempAlarmsStatusLabels[i]->ForeColor = System::Drawing::Color::Red;

			}
			else {

				// Update the status label string and color of the temperature alarm
				GlobalVariables::TempAlarmsStatusLabels[i]->Text = "Normal";
				GlobalVariables::TempAlarmsStatusLabels[i]->ForeColor = System::Drawing::Color::White;

			}

		}

	}

}

void RMH_ThermalViewer_ReadTemperatureAlarmStatus(unsigned char TemperatureAlarmIndex, double TemperatureAlarmSourcePointer) {

	// This routine checks whether an active temperature alarm has been triggered

	// Is the selected temperature alarm enabled
	if (EnabledTempAlarmsArray[TemperatureAlarmIndex] == true) {

		// Check the type of the temperature alarm
		switch (TempAlarmsConfigType[TemperatureAlarmIndex]) {

			// The temperature alarm is a "Trigger Above Temp" type alarm
			case _TempAlarmType_Above: 

				// Check whether the source data of the temperature alarm is higher than the high set point of the alarm
				if (TemperatureAlarmSourcePointer >= TempAlarmsHighTempValues[TemperatureAlarmIndex]) {

					// Update the trigger status of the temperature alarm
					AlarmsTriggerStatusArray[TemperatureAlarmIndex] = true;

				}
				else {

					// Update the trigger status of the temperature alarm
					AlarmsTriggerStatusArray[TemperatureAlarmIndex] = false;

				}
				
			break;

			// The temperature alarm is a "Trigger Below Temp" type alarm
			case _TempAlarmType_Below: 

				// Check whether the source data of the temperature alarm is lower than the low set point of the alarm
				if (TemperatureAlarmSourcePointer <= TempAlarmsLowTempValues[TemperatureAlarmIndex]) {

					// Update the trigger status of the temperature alarm
					AlarmsTriggerStatusArray[TemperatureAlarmIndex] = true;

				}
				else {

					// Update the trigger status of the temperature alarm
					AlarmsTriggerStatusArray[TemperatureAlarmIndex] = false;

				}
				
			break;

			// The temperature alarm is a "Temp Window Trigger" type alarm
			case _TempAlarmType_Window:

				// Check whether the source data of the temperature alarm is within the set temperature window
				if (TemperatureAlarmSourcePointer > TempAlarmsLowTempValues[TemperatureAlarmIndex] && TemperatureAlarmSourcePointer < TempAlarmsHighTempValues[TemperatureAlarmIndex]) {

					// Update the trigger status of the temperature alarm
					AlarmsTriggerStatusArray[TemperatureAlarmIndex] = false;

				}
				else {

					// Update the trigger status of the temperature alarm
					AlarmsTriggerStatusArray[TemperatureAlarmIndex] = true;

				}
	
			break;

		}

	}

}

void RMH_ThermalViewer_MonitorEnabledTempAlarmsStatus() {

	// This routine checks the triggered state of the active temperature alarms

	// Read and update the status of the temperature alarms
	RMH_ThermalViewer_ReadTemperatureAlarmStatus(_TemperatureAlarm_1, *TempAlarm1DataSourcePointer);
	RMH_ThermalViewer_ReadTemperatureAlarmStatus(_TemperatureAlarm_2, *TempAlarm2DataSourcePointer);
	RMH_ThermalViewer_ReadTemperatureAlarmStatus(_TemperatureAlarm_3, *TempAlarm3DataSourcePointer);
	RMH_ThermalViewer_ReadTemperatureAlarmStatus(_TemperatureAlarm_4, *TempAlarm4DataSourcePointer);
	RMH_ThermalViewer_ReadTemperatureAlarmStatus(_TemperatureAlarm_5, *TempAlarm5DataSourcePointer);

}

void RMH_ThermalViewer_OpdateTempAlarmTriggerSoundTimer(System::Object^ sender) {

	// This routine enables or disables the warning sound timer of the temperature alarms

	// Cast the sender object as a WinForms CheckBox object
	System::Windows::Forms::CheckBox^ CheckBox = (System::Windows::Forms::CheckBox^)sender;

	// Check whether the warning sound of the alarms should be enabled
	if (CheckBox->Checked == true) {

		// Update the active state of the warning sound timer of the temperature alarms
		TempAlarmTriggerSoundFlag = true;

		// Enable the warning sound timer of the temperature alarms
		GlobalVariables::GlobalAlarmSoundTimer->Enabled = true;

	}
	else {

		// Update the active state of the warning sound timer of the temperature alarms
		TempAlarmTriggerSoundFlag = false;

		// Disable the warning sound timer of the temperature alarms
		GlobalVariables::GlobalAlarmSoundTimer->Enabled = false;

	}
	
}

void RMH_ThermalViewer_AlarmSoundTimerTickEventHandler() {

	// This routine handles the trigger events of the warning sound timer of the temperature alarms 

	// Is the warning sound of the temperature alarms enabled
	if (TempAlarmTriggerSoundFlag == true) {

		// Check whether any alarms have been triggered
		if (AlarmsTriggerStatusArray[_TemperatureAlarm_1] == true ||
			AlarmsTriggerStatusArray[_TemperatureAlarm_2] == true ||
			AlarmsTriggerStatusArray[_TemperatureAlarm_3] == true ||
			AlarmsTriggerStatusArray[_TemperatureAlarm_4] == true ||
			AlarmsTriggerStatusArray[_TemperatureAlarm_5] == true) {

			// Play the alarm warning sound
			System::Media::SystemSounds::Hand->Play();

		}

	}

}

void RMH_ThermalViewer_EnableAlarmTriggerEvents(System::Object^ sender) {

	// This routine enables the trigger events of the temperature alarms

	// Cast the sender object as a WinForms CheckBox object
	System::Windows::Forms::CheckBox^ CheckBox = (System::Windows::Forms::CheckBox^)sender;

	// Update the enable flag of the trigger events of the temperature alarms
	TempAlarmsTriggerEventsEnableFlag = (bool)CheckBox->Checked;

	// Check the state of the checkbox
	if (TempAlarmsTriggerEventsEnableFlag == true) {

		// Configure the trigger timer interval 
		GlobalVariables::GlobalAlarmTriggerEventTimer->Interval = (unsigned int)(GlobalVariables::GlobalAlarmTriggerEventsIntervalUpDown->Value * 1000);

		// Enable the trigger event timer of the temperature alarms
		GlobalVariables::GlobalAlarmTriggerEventTimer->Enabled = true;

	}
	else {

		// Disable the trigger event timer of the temperature alarms
		GlobalVariables::GlobalAlarmTriggerEventTimer->Enabled = false;

	}

}

void RMH_ThermalViewer_UpdateAlarmsTriggerEventResetButtonsBorderColor(unsigned char TemperatureAlarmIndex, bool TriggerEventExecutedFlag) {

	// This routine updates the border color of the "Trigger event has been executed" status buttons

	// Selection of the temperature alarm index
	switch (TemperatureAlarmIndex) {

		// Update the border color of the temperature alarm 1 button
		case _TemperatureAlarm_1:  

			// Has the trigger event of the temp alarm been executed
			if (TriggerEventExecutedFlag == true) {

				// Update the button border color
				GlobalVariables::GlobalAlarm1TriggerEventResetButton->FlatAppearance->BorderColor = System::Drawing::Color::Red;

			}
			else {

				// Update the button border color
				GlobalVariables::GlobalAlarm1TriggerEventResetButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

			}
				
		break;

		// Update the border color of the temperature alarm 2 button
		case _TemperatureAlarm_2:

			// Has the trigger event of the temp alarm been executed
			if (TriggerEventExecutedFlag == true) {

				// Update the button border color
				GlobalVariables::GlobalAlarm2TriggerEventResetButton->FlatAppearance->BorderColor = System::Drawing::Color::Red;

			}
			else {

				// Update the button border color
				GlobalVariables::GlobalAlarm2TriggerEventResetButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

			}

		break;

		// Update the border color of the temperature alarm 3 button
		case _TemperatureAlarm_3:

			// Has the trigger event of the temp alarm been executed
			if (TriggerEventExecutedFlag == true) {

				// Update the button border color
				GlobalVariables::GlobalAlarm3TriggerEventResetButton->FlatAppearance->BorderColor = System::Drawing::Color::Red;

			}
			else {

				// Update the button border color
				GlobalVariables::GlobalAlarm3TriggerEventResetButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

			}

		break;

		// Update the border color of the temperature alarm 4 button
		case _TemperatureAlarm_4:

			// Has the trigger event of the temp alarm been executed
			if (TriggerEventExecutedFlag == true) {

				// Update the button border color
				GlobalVariables::GlobalAlarm4TriggerEventResetButton->FlatAppearance->BorderColor = System::Drawing::Color::Red;

			}
			else {

				// Update the button border color
				GlobalVariables::GlobalAlarm4TriggerEventResetButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

			}

		break;

		// Update the border color of the temperature alarm 5 button
		case _TemperatureAlarm_5:

			// Has the trigger event of the temp alarm been executed
			if (TriggerEventExecutedFlag == true) {

				// Update the button border color
				GlobalVariables::GlobalAlarm5TriggerEventResetButton->FlatAppearance->BorderColor = System::Drawing::Color::Red;

			}
			else {

				// Update the button border color
				GlobalVariables::GlobalAlarm5TriggerEventResetButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

			}

		break;

	}

}

void RMH_ThermalViewer_ResetAlarmTriggerEventExecutedFlag(System::Object^ sender) {

	// This routine resets the "Trigger event has been executed" flag for the alarm tag read

	// Cast the sender object as a WinForms Button object
	System::Windows::Forms::Button^ TriggerResetButton = (System::Windows::Forms::Button^)sender;

	// Read the identification tag of the pressed button
	unsigned int TriggerEventResetButtonTag = Convert::ToInt32(TriggerResetButton->Tag);

	// Reset the "Trigger event has been executed" flag for the associated temperature alarm
	TriggerEventExecutedFlag[TriggerEventResetButtonTag] = false;

	// Update the border color of the associated trigger event reset button
	RMH_ThermalViewer_UpdateAlarmsTriggerEventResetButtonsBorderColor(TriggerEventResetButtonTag, TriggerEventExecutedFlag[TriggerEventResetButtonTag]);

}

void RMH_ThermalViewer_HandleTempAlarmTriggerActionEvent(unsigned char TemperatureAlarmIndex) {

	// This routine handles the trigger action event of a triggered alarm

	// Check whether the selected temperature alarm is enabled
	if (EnabledTempAlarmsArray[TemperatureAlarmIndex] == true) {

		// Check whether the temperature alarm has been triggered
		if (AlarmsTriggerStatusArray[TemperatureAlarmIndex] == true) {

			// Execute the trigger event only if it has not already been triggered
			// or if the trigger event "has been executed" flag is 'false'
			if (TriggerEventExecutedFlag[TemperatureAlarmIndex] == false) {

				// Check the alarm trigger action configuration
				switch (TempAlarmsTriggerAction[TemperatureAlarmIndex]) {

					// -------------------------------------------------------------------------- //

					// Execute the alarm trigger action
					case _TempAlarmTriggerAction_None: break;

					// -------------------------------------------------------------------------- //

					case _TempAlarmTriggerAction_StartDataLogging:

						// Start temperature data logging session (automatic start - no warning window)
						RMH_ThermalViewer_StartDataLogging(false);

					break;

					// -------------------------------------------------------------------------- //

					case _TempAlarmTriggerAction_StopDataLogging:

						// Stop temperature data logging session
						RMH_ThermalViewer_StopDataLogging();

					break;

					// -------------------------------------------------------------------------- //

					case _TempAlarmTriggerAction_StartVideoRecording:

						// Update the video recording flag - start recording
						VideoRecordingStartedFlag = true;
						// Start video recording
						RMH_ThermalViewer_StartStopVideoRecording();

					break;

					// -------------------------------------------------------------------------- //

					case _TempAlarmTriggerAction_StopVideoRecording:

						// Update the video recording flag - stop recording
						VideoRecordingStartedFlag = false;
						// Stop video recording
						RMH_ThermalViewer_StartStopVideoRecording();

					break;

					// -------------------------------------------------------------------------- //

					case _TempAlarmTriggerAction_SaveSnapshot:

						// Save a live view snapshot
						RMH_ThermalViewer_SaveLiveViewSnapshot();

					break;

					// -------------------------------------------------------------------------- //

					case _TempAlarmTriggerAction_SaveFullFrameTempData:

						// Generate and save a full-frame temperature data CSV file
						RMH_ThermalViewer_SaveFullFrameTemperatureDataToCSVFile();

					break;

					// -------------------------------------------------------------------------- //

				}

				// Update the alarm trigger event "has been executed" flag
				TriggerEventExecutedFlag[TemperatureAlarmIndex] = true;

				// Update the border color of the associated trigger event reset button
				RMH_ThermalViewer_UpdateAlarmsTriggerEventResetButtonsBorderColor(TemperatureAlarmIndex, TriggerEventExecutedFlag[TemperatureAlarmIndex]);

			}

		}

	}

}

void RMH_ThermalViewer_AlarmTriggerEventTimerTickEventHandler() {

	// This routine handles the trigger events of the trigger event timer of the temperature alarms 

	// Execute the trigger events of the active temperature alarms
	RMH_ThermalViewer_HandleTempAlarmTriggerActionEvent(_TemperatureAlarm_1);
	RMH_ThermalViewer_HandleTempAlarmTriggerActionEvent(_TemperatureAlarm_2);
	RMH_ThermalViewer_HandleTempAlarmTriggerActionEvent(_TemperatureAlarm_3);
	RMH_ThermalViewer_HandleTempAlarmTriggerActionEvent(_TemperatureAlarm_4);
	RMH_ThermalViewer_HandleTempAlarmTriggerActionEvent(_TemperatureAlarm_5);

}

// ------------------- General And Periodic Trigger Handling Routines -------------------- //

void RMH_ThermalViewer_TogglePeriodicTriggerTimer() {

	// This routine enables or disables the periodic trigger timer

	// Toggle the enable flag of the periodic trigger timer
	PeriodicTriggerTimerEnableFlag = !PeriodicTriggerTimerEnableFlag;

	// If the live view stream is in STOP mode
	if (LiveViewRunStopFlag == false) {

		// Reset the enable flag of the periodic trigger timer
		PeriodicTriggerTimerEnableFlag = false;

	}

	// Handle the new state of the enable flag
	if (PeriodicTriggerTimerEnableFlag == true) {

		// Enable the periodic trigger timer
		GlobalVariables::GlobalPeriodicTriggerTimer->Enabled = true;

		// Set the execution interval of the trigger timer
		GlobalVariables::GlobalPeriodicTriggerTimer->Interval = 1000;

		// Update the button border color
		GlobalVariables::GlobalPeriodicTimerTriggerButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Disable the periodic trigger timer
		GlobalVariables::GlobalPeriodicTriggerTimer->Enabled = false;

		// Reset the button border color
		GlobalVariables::GlobalPeriodicTimerTriggerButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	}

}

void RMH_ThermalViewer_EnableDisableSelectedPeriodicTriggerEvent(System::Object^ sender) {

	// This routine enables or disables the selected periodic trigger event 

	// Cast the sender object as a WinForms CheckBox object
	System::Windows::Forms::CheckBox^ CheckBoxTag = (System::Windows::Forms::CheckBox^)sender;

	// Read the identification tag of the selected CheckBox
	unsigned int TriggerEventResetButtonTag = Convert::ToInt32(CheckBoxTag->Tag);

	// Enable or disable the selected periodic trigger event
	PeriodicTriggerEventEnableFlags[TriggerEventResetButtonTag] = GlobalVariables::GlobalPeriodicEventnEnableCheckBox[TriggerEventResetButtonTag]->Checked;

	// If the periodic trigger timer has been enabled
	if (GlobalVariables::GlobalPeriodicEventnEnableCheckBox[TriggerEventResetButtonTag]->Checked == true) {

		// Disable the associated configuration GUI elements
		GlobalVariables::GlobalPeriodicEventnComboBox[TriggerEventResetButtonTag]->Enabled = false;
		GlobalVariables::GlobalPeriodicEventIntervalnUpDown[TriggerEventResetButtonTag]->Enabled = false;
		GlobalVariables::GlobalPeriodicEventnDisableCheckBox[TriggerEventResetButtonTag]->Enabled = false;

	}
	else {

		// Enable the associated configuration GUI elements
		GlobalVariables::GlobalPeriodicEventnComboBox[TriggerEventResetButtonTag]->Enabled = true;
		GlobalVariables::GlobalPeriodicEventIntervalnUpDown[TriggerEventResetButtonTag]->Enabled = true;
		GlobalVariables::GlobalPeriodicEventnDisableCheckBox[TriggerEventResetButtonTag]->Enabled = true;

	}

}

void RMH_ThermalViewer_DisablePeriodicTriggerEventIndex(unsigned int PeriodicTriggerEvent) {

	// This routine disables the selected periodic trigger event 

	/*
	
		Calculate the normalized Gaussian kernel value

		// Periodic Trigger Event Number Macros
		#define _PeriodicTriggerEvent_1                               0
		#define _PeriodicTriggerEvent_2                               1
		#define _PeriodicTriggerEvent_3                               2
		#define _PeriodicTriggerEvent_4                               3
		#define _PeriodicTriggerEvent_5                               4
	
	*/

	// Disable the selected periodic trigger event
	PeriodicTriggerEventEnableFlags[PeriodicTriggerEvent] = false;
	GlobalVariables::GlobalPeriodicEventnEnableCheckBox[PeriodicTriggerEvent]->Checked = false;

}

void RMH_ThermalViewer_ExecuteTriggerEventIndex(unsigned short TriggerEventFunction) {

	// This routine executes the selected trigger event function from the given event function index

	// Check which periodic trigger event function has been set
	switch (GlobalVariables::GlobalPeriodicEventnComboBox[TriggerEventFunction]->SelectedIndex) {

		// -------------------------------------------------------------------------- //

		// Execute the associated periodic trigger event function
		case _TriggerEventFunction_None: 
			
			// Disable the selected periodic trigger event 
			RMH_ThermalViewer_DisablePeriodicTriggerEventIndex(TriggerEventFunction);

		break;

		// Execute the associated periodic trigger event function
		case _TriggerEventFunction_StartDataLogging:

			// Start temperature data logging session (automatic start - no warning window)
			RMH_ThermalViewer_StartDataLogging(false);

		break;

		// Execute the associated periodic trigger event function
		case _TriggerEventFunction_StopDataLogging:

			// Stop temperature data logging session
			RMH_ThermalViewer_StopDataLogging();

		break;

		// Execute the associated periodic trigger event function
		case _TriggerEventFunction_StartVideoRecording:

			// Update the video recording flag - start recording
			VideoRecordingStartedFlag = true;
			// Start video recording
			RMH_ThermalViewer_StartStopVideoRecording();

		break;

		// Execute the associated periodic trigger event function
		case _TriggerEventFunction_StopVideoRecording:

			// Update the video recording flag - stop recording
			VideoRecordingStartedFlag = false;
			// Stop video recording
			RMH_ThermalViewer_StartStopVideoRecording();

		break;

		// Execute the associated periodic trigger event function
		case _TriggerEventFunction_SaveSnapshot:

			// Save a live view snapshot
			RMH_ThermalViewer_SaveLiveViewSnapshot();

		break;

		// Execute the associated periodic trigger event function
		case _TriggerEventFunction_SaveFullFrameTempData:

			// Generate and save a full-frame temperature data CSV file
			RMH_ThermalViewer_SaveFullFrameTemperatureDataToCSVFile();

		break;

		// -------------------------------------------------------------------------- //

	}

}

void RMH_ThermalViewer_ExecuteSelectedPeriodicTriggerEvent(unsigned int PeriodicTriggerEvent) {

	// This routine executes the configured periodic trigger event, if enabled.

	/*

		Calculate the normalized Gaussian kernel value

		// Periodic Trigger Event Number Macros
		#define _PeriodicTriggerEvent_1                               0
		#define _PeriodicTriggerEvent_2                               1
		#define _PeriodicTriggerEvent_3                               2
		#define _PeriodicTriggerEvent_4                               3
		#define _PeriodicTriggerEvent_5                               4

	*/

	// Check whether the selected periodic trigger event is enabled
	if (PeriodicTriggerEventEnableFlags[PeriodicTriggerEvent] == true) {

		// Increment the timeout counter variable of the selected periodic trigger event
		PeriodicEventTriggerCounter[PeriodicTriggerEvent] = PeriodicEventTriggerCounter[PeriodicTriggerEvent] + 1;

		// Check whether the selected periodic trigger event has reached its set interval value
		if (PeriodicEventTriggerCounter[PeriodicTriggerEvent] >= GlobalVariables::GlobalPeriodicEventIntervalnUpDown[PeriodicTriggerEvent]->Value) {

			// Reset the timeout counter variable of the selected periodic trigger event
			PeriodicEventTriggerCounter[PeriodicTriggerEvent] = 0;

			// Execute the configured periodic trigger event function
			RMH_ThermalViewer_ExecuteTriggerEventIndex(PeriodicTriggerEvent);

			// Check whether the trigger event execution should be reset after the first execution
			if (GlobalVariables::GlobalPeriodicEventnDisableCheckBox[PeriodicTriggerEvent]->Checked == true) {

				// Disable the selected periodic trigger event 
				RMH_ThermalViewer_DisablePeriodicTriggerEventIndex(PeriodicTriggerEvent);

			}

		}

	}
	else {

		// Reset the timeout counter variable of the selected periodic trigger event
		PeriodicEventTriggerCounter[PeriodicTriggerEvent] = 0;

	}

}

void RMH_ThermalViewer_PeriodicTriggerEventTimerTickEventHandler() {

	// This routine handles the events of the periodic trigger event timer 

	// Execute all enabled periodic trigger event functions
	RMH_ThermalViewer_ExecuteSelectedPeriodicTriggerEvent(_PeriodicTriggerEvent_1);
	RMH_ThermalViewer_ExecuteSelectedPeriodicTriggerEvent(_PeriodicTriggerEvent_2);
	RMH_ThermalViewer_ExecuteSelectedPeriodicTriggerEvent(_PeriodicTriggerEvent_3);
	RMH_ThermalViewer_ExecuteSelectedPeriodicTriggerEvent(_PeriodicTriggerEvent_4);
	RMH_ThermalViewer_ExecuteSelectedPeriodicTriggerEvent(_PeriodicTriggerEvent_5);
	
	// Check whether all trigger events are disabled
	if (PeriodicTriggerEventEnableFlags[_PeriodicTriggerEvent_1] == false &&
		PeriodicTriggerEventEnableFlags[_PeriodicTriggerEvent_2] == false &&
		PeriodicTriggerEventEnableFlags[_PeriodicTriggerEvent_3] == false &&
		PeriodicTriggerEventEnableFlags[_PeriodicTriggerEvent_4] == false &&
		PeriodicTriggerEventEnableFlags[_PeriodicTriggerEvent_5] == false) {

		// Disable the periodic trigger events
		PeriodicTriggerTimerEnableFlag = true;
		RMH_ThermalViewer_TogglePeriodicTriggerTimer();

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "No Periodic Trigger Events Are Enabled...", _StatusMessageType_Warning);

	}

}

// ---------------------- Emissivity Table Screen Handling Routines ----------------------- //

void RMH_ThermalViewer_LoadEmissivisyTableValueToThermalCamera(System::Windows::Forms::DataGridViewCellEventArgs^ e) {

	// This routine loads the selected emissivity table value into the thermal camera and updates the associated GUI elements

	// Read the temporary array data and sort the kernel array
	float DataGridViewRowIndex;
	bool SetNewEmissivityConfigFlag = true;

	// Read which row cell has been clicked 
	DataGridViewRowIndex = e->RowIndex;

	// Check for the minimum emissivity table index 
	if (DataGridViewRowIndex < 0.0) {

		// Set to the lowest allowed emissivity table index 
		DataGridViewRowIndex = 0;

		// Update the new emissivity config flag
		SetNewEmissivityConfigFlag = false;

	}

	// Check for the maximum emissivity table index 
	if (DataGridViewRowIndex >= _EmissivityTableNumberOfElements) {

		// Set to the highest allowed emissivity table index 
		DataGridViewRowIndex = _EmissivityTableNumberOfElements - 1;

		// Update the new emissivity config flag
		SetNewEmissivityConfigFlag = false;

	}

	// Should a new emissivity configuration be written to the camera
	if (SetNewEmissivityConfigFlag == true) {

		// Write the selected emissivity value to the "Thermal Camera Configuration" menu UpDown
		GlobalVariables::CameraConfigNumericUpDowns[4]->Value = (System::Decimal)MaterialEmissivityValues[(unsigned int)DataGridViewRowIndex];

		// Write/set the configured camera configuration parameters to the camera memory
		RMH_ThermalViewer_SetCameraConfigParameters();

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Material Sellected: " + EmissivityMaterialNames[(unsigned int)DataGridViewRowIndex], _StatusMessageType_Normal);
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Material Emissivity: " + RMH_Conversion_FloatToStdString(MaterialEmissivityValues[(unsigned int)DataGridViewRowIndex], 2), _StatusMessageType_Normal);
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "New Emissivity Value Has Been Set!", _StatusMessageType_Success);

	}

}

// --------------------- Camera Auto Calibration Handling Routines ---------------------- //

void RMH_ThermalViewer_ToggleCameraAutoShutterCalibrationTimer() {

	// This routine enables or disables the auto calibration feature timer

	// Toggle the auto calibration enable flag
	AutoShutterCalEnableFlag = !AutoShutterCalEnableFlag;

	// Should automatic shutter calibration be enabled or disabled
	if (AutoShutterCalEnableFlag == true) {

		// Update the button border color
		GlobalVariables::GlobalAutoShutterCalButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

		// Configure the timer period
		GlobalVariables::GlobalAutoCalTimer->Interval = RMH_ThermalViewer_AutoCalibrationPeriodMilliSec();

		// Enable the auto calibration timer
		GlobalVariables::GlobalAutoCalTimer->Enabled = true;

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Automatic Shutter Calibration Is Enabled", _StatusMessageType_Success);

	}
	else {

		// Reset the button border color
		GlobalVariables::GlobalAutoShutterCalButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

		// Disable the auto calibration timer
		GlobalVariables::GlobalAutoCalTimer->Enabled = false;

	}

	// Update the button graphic
	GlobalVariables::GlobalAutoShutterCalButton->Refresh();

}

int RMH_ThermalViewer_AutoCalibrationPeriodMilliSec() {

	// Returns the "Auto Calibration Period [Sec]" setting in milliseconds (rounded, so a period like 60.5 s is not cut to 60 s)
	double PeriodSec = System::Decimal::ToDouble(GlobalVariables::GlobalAutoCalPeriodUpDown->Value);

	return (int)System::Math::Round(PeriodSec * 1000.0);

}

void RMH_ThermalViewer_ApplyAutoCalibrationPeriod() {

	// This routine applies a changed "Auto Calibration Period [Sec]" to the running automatic shutter calibration timer.
	// Before, the period was only read when the automatic shutter calibration was switched on, so changing it while it was running had no effect.

	// Is the automatic shutter calibration not running - the new period is used when it is enabled
	if (AutoShutterCalEnableFlag == false) { return; }

	if (GlobalVariables::GlobalAutoCalTimer == nullptr || GlobalVariables::GlobalAutoCalPeriodUpDown == nullptr) { return; }

	int PeriodMilliSec = RMH_ThermalViewer_AutoCalibrationPeriodMilliSec();

	// Set the new period and restart the timer, so the next calibration comes one new period from now
	GlobalVariables::GlobalAutoCalTimer->Enabled = false;
	GlobalVariables::GlobalAutoCalTimer->Interval = PeriodMilliSec;
	GlobalVariables::GlobalAutoCalTimer->Enabled = true;

	// The period as text with at most one decimal (60 or 60.5)
	int Tenths = (int)System::Math::Round(PeriodMilliSec / 100.0);
	std::string PeriodText = std::to_string(Tenths / 10);
	if (Tenths % 10 != 0) { PeriodText += "." + std::to_string(Tenths % 10); }

	// Write GUI status message
	if (GlobalVariables::GlobalGUIInfoTextArea != nullptr) {

		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Auto Calibration Period Changed To " + PeriodText + " s - The Next Automatic Calibration Is In " + PeriodText + " s.", _StatusMessageType_Normal);

	}

}

bool RMH_ThermalViewer_AutoStartSelectAndConnectCamera() {

	// This routine is part of the automatic start-up sequence - it selects the configured thermal camera in the camera
	// ComboBox and connects to it (the same as pressing the "Connect" button, without the information dialog)
	// The routine returns true when the camera is connected

	// Find the position of the configured camera in the camera selection ComboBox
	int CameraPosition = RMH_FindCameraDisplayPosition(_AutoStart_CameraIndex);

	// Was the camera found in the list
	if (CameraPosition < 0) {

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Auto Start: The Configured Thermal Camera Is Not In The Camera List.", _StatusMessageType_Warning);

		return false;

	}

	// Is the camera not already selected
	if (GlobalVariables::GlobalCameraSourceDropList->SelectedIndex != CameraPosition) {

		// Select the camera in the camera selection ComboBox
		GlobalVariables::GlobalCameraSourceDropList->SelectedIndex = CameraPosition;

	}

	// Write GUI status message
	RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Auto Start: Connecting To The Thermal Camera...", _StatusMessageType_Normal);

	// Connect to the selected thermal camera
	RMH_IRThermalCamera_ConnectToThermalCameraOrAnalysisMode();

	// Connecting clears the status message area - show the custom build message again
	RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, _CustomBuild_StartupMessage, _StatusMessageType_Success);

	// Return whether the camera is connected
	return (IRCamera.ConnectedFlag == true);

}

bool RMH_ThermalViewer_AutoStartEnablePeriodicCalibration() {

	// This routine is part of the automatic start-up sequence - it enables periodic shutter calibration with the configured period
	// (the camera itself is calibrated before this by pressing the "Calibrate Camera" button of the stream window)
	// The routine returns true when the sequence was executed

	// Is no thermal camera connected
	if (IRCamera.ConnectedFlag == false) { return false; }

	// Set the automatic shutter calibration period
	GlobalVariables::GlobalAutoCalPeriodUpDown->Value = System::Decimal(_AutoStart_PeriodicCalibrationPeriodSec);

	// Is periodic shutter calibration not already enabled
	if (AutoShutterCalEnableFlag == false) {

		// Enable periodic shutter calibration (the same as pressing the "Press The Button To Enable periodic Shutter Calibration" button)
		RMH_ThermalViewer_ToggleCameraAutoShutterCalibrationTimer();

	}

	return true;

}

void RMH_ThermalViewer_ToggleCameraDriftBasedCalibrationTimer() {

	// This routine enables or disables the temperature-drift-based calibration feature 

	// Toggle the temperature-drift-based calibration enable flag
	DriftBasedCalEnableFlag = !DriftBasedCalEnableFlag;

	// Should temperature-drift-based calibration be enabled or disabled
	if (DriftBasedCalEnableFlag == true) {

		// Update the button border color
		GlobalVariables::GlobalSensorDriftCalButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

		// Configure the timer period
		GlobalVariables::GlobalDriftCalTimer->Interval = 2000;

		// Enable the auto calibration timer
		GlobalVariables::GlobalDriftCalTimer->Enabled = true;

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Temperature Drift Base Calibration Is Enabled", _StatusMessageType_Success);

	}
	else {

		// Reset the button border color
		GlobalVariables::GlobalSensorDriftCalButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

		// Disable the auto calibration timer
		GlobalVariables::GlobalDriftCalTimer->Enabled = false;

	}

	// Update the button graphic
	GlobalVariables::GlobalAutoShutterCalButton->Refresh();

}

void RMH_ThermalViewer_ReadThermalCameraInternalTemps() {

	// This routine reads and shows the internal detector, core and shutter temperatures of the camera

	// Read the temporary array data and sort the kernel array
	float CameraDetectorTemp = (IRCamera.temp_fpa * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;
	float CameraCoreTemp = (IRCamera.temp_core * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;
	float CameraShutterTemp = (IRCamera.temp_shutter * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;
	
	// Update the internal temperature labels of the camera
	GlobalVariables::GlobalCameraDetectorTempLabel->Text = "Camera Detector: " + CameraDetectorTemp.ToString("F3") + GlobalVariables::DefaultTempUnitString;
	GlobalVariables::GlobalCameraCoreTempLabel->Text = "Camera Core: " + CameraCoreTemp.ToString("F3") + GlobalVariables::DefaultTempUnitString;
	GlobalVariables::GlobalCameraShutterTempLabel->Text = "Camera Shutter: " + CameraShutterTemp.ToString("F3") + GlobalVariables::DefaultTempUnitString;

}

// ---------------- Camera Disconnect Or Mode Change Handling Routines ---------------- //

void RMH_ThermalViewer_HandleSellectedDeviceOrModeChange() {

	// This routine handles the actions when the camera source ComboBox item changes

	// ----------------------------------- Reset Temperature Range States ----------------------------------- //

	// Reset the thermal camera high-range flag
	ThermalCameraHighRangeFlag = false;

	// Update the temperature range button border color
	GlobalVariables::GlobalTempRangeButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	// Update the IR camera device temperature range variable
	IRCamera.CurrentIRTempRangeFlag = 1;

	// -------------------------------------------------------------------------------------------------------- //

	// Disable the camera configuration GUI components
	RMH_ThermalViewer_EnableCameraConfigurationControls(false);

	// Reset the auto calibration enable flag - false after execution of the associated routine
	AutoShutterCalEnableFlag = true;
	// Disable the automatic shutter calibration feature timer
	RMH_ThermalViewer_ToggleCameraAutoShutterCalibrationTimer();
	// Disable the auto shutter calibration button in the settings menu
	GlobalVariables::GlobalAutoShutterCalButton->Enabled = false;

	// Disable the camera disconnect button
	GlobalVariables::GlobalDisconnectButton->Enabled = false;
	// Disable the calibration button in the live view tools panel
	GlobalVariables::GlobalCalibrateCameraButton->Enabled = false;
	// Disable the temperature-drift-based calibration button in the settings menu
	GlobalVariables::GlobalSensorDriftCalButton->Enabled = false;
	// Disable the temperature range button in the live view tools panel
	GlobalVariables::GlobalTempRangeButton->Enabled = false;
	// Disable the recording button in the live view tools panel
	GlobalVariables::GlobalRecordingButton->Enabled = false;

	// Check whether the video playback form is open
	if (VideoPlaybackControlsFormIsOpenFlag == true) {

		// Disable the play, forward and back buttons
		GlobalVariables::VideoPlaybackForwardStepButton->Enabled = false;
		GlobalVariables::VideoPlaybackBackwardStepButton->Enabled = false;
		GlobalVariables::VideoPlaybackPlayStopButton->Enabled = false;

	}

	// Loop through the whole array of menu buttons of the main form GUI
	for (unsigned int i = 0; i < GlobalVariables::MainGUILeftMenuButtons->Length; i++) {

		// Disable the left menu buttons of the main GUI form - except the "Settings" menu button
		GlobalVariables::MainGUILeftMenuButtons[i]->Enabled = false;

	}

	// Disable the GUI update timer
	GlobalVariables::GlobalMainGUIUpdateTimer->Enabled = false;
	GlobalVariables::GlobalMainGUIUpdateTimer->Stop();

	// Check whether a camera was connected
	if (IRCamera.ConnectedFlag == true) {
		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Thermal Camera Has Been Disconnected And The Video Stream Has Stopped!", _StatusMessageType_Normal);
	}

	// Reset the camera "isStreaming" status flag
	IRCamera.isStreaming = false;
	// Update the camera connect status flag
	IRCamera.ConnectedFlag = false;

	// Only if "Recording Analysis" mode is not active
	if (InRecordingAnalysisModeFlag == false && InSnapShotAnalysisModeFlag == false) {

		// Stop the camera video capture
		RMH_IRThermalCamera_StopCapturing();
		// Stop video capture and close the camera - if a camera is active
		RMH_IRThermalCamera_CloseIRCameraDevice();

	}

	// Is "Snapshot Analysis" mode selected
	if (GlobalVariables::GlobalCameraSourceDropList->SelectedIndex == _SnapShotAnalysisMode) { 

		// Update the connect button label text
		GlobalVariables::GlobalConnectButton->Text = L"Click To\r\nBrowse And Open\r\nSnapShot File";
		// Update the connect button border color 
		GlobalVariables::GlobalConnectButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	}
	else if (GlobalVariables::GlobalCameraSourceDropList->SelectedIndex == _RecordingAnalysisMode) { // Is "Recording Analysis" mode selected

		// Update the connect button label text
		GlobalVariables::GlobalConnectButton->Text = L"Click To\r\nBrowse And Open\r\nVideo File";
		// Update the connect button border color 
		GlobalVariables::GlobalConnectButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	}
	else {

		// Reset the connect button label text
		GlobalVariables::GlobalConnectButton->Text = L"Connect";
		// Update the connect button border color 
		GlobalVariables::GlobalConnectButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	}

	// Close the "Recording Analysis" mode video file, if it is open
	RMH_VideoFileReading_CloseRecordingAnalysisModeFile();

	// If "Recording Analysis" mode is active
	if (InRecordingAnalysisModeFlag == true) {

		// Close the video playback controls panel form
		CloseVideoPlayBackControlsFormFlag = true;

	}

	// Reset the "in Recording Analysis mode" flag
	InRecordingAnalysisModeFlag = false;
	// Reset the "in Snapshot Analysis mode" flag
	InSnapShotAnalysisModeFlag = false;

}

void RMH_ThermalViewer_HandleCameraDisconnectedEvents(bool ShowStatusMEssageFlag) {

	// This routine handles the events when the camera connection is lost during video streaming

	// Must not be done in "Recording Analysis" mode and "Snapshot Analysis" mode
	if (InRecordingAnalysisModeFlag == false && InSnapShotAnalysisModeFlag == false) {

		// Check whether the camera connection was lost
		if (RMH_IRThermalCamera_CheckForCameraDisconnection()) {

			// Write GUI status message
			if (ShowStatusMEssageFlag == true) { RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Connection To The Thermal Camera Was Lost!", _StatusMessageType_Error); }

			// Handle the GUI state on lost camera connection or "mode" change
			RMH_ThermalViewer_HandleSellectedDeviceOrModeChange();

		}

	}

}

// --------------------- Camera Temperature Unit Handling Routines ---------------------- //

void RMH_ThermalViewer_ChangeTemperatureUnit(System::Object^ sender) {

	// This routine handles the temperature unit buttons, as a nested callback for all three buttons.
	// The routine also handles the events and actions when the temperature unit is changed, for all temperature measurements.

	// Cast the sender object as a WinForms Button object
	System::Windows::Forms::Button^ PressedTempUnitButton = (System::Windows::Forms::Button^)sender;

	// Read the identification tag of the pressed button
	unsigned int ButtonTag = Convert::ToInt32(PressedTempUnitButton->Tag);

	// Check that the newly selected temperature unit is not the current one
	if (TempUnitState != ButtonTag) {

		// Which button has been pressed - read the button tag
		switch (ButtonTag) {

			// Celsius button
			case 1:

				// Update the button border color
				GlobalVariables::TempUnitButtons[0]->FlatAppearance->BorderColor = System::Drawing::Color::Lime;
				GlobalVariables::TempUnitButtons[1]->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);
				GlobalVariables::TempUnitButtons[2]->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

				// Update the scaling factor of the temperature unit from Celsius
				TemperatureUnitScaleFactor = 1.0;
				// Update the offset value of the temperature unit from Celsius
				TemperatureUnitOffsetFactor = 0.0;

				// Update the temp unit status old state
				TempUnitOldstate = TempUnitState;
				// Update the temperature unit status value
				TempUnitState = 1;

				// Update the default temperature unit string
				GlobalVariables::DefaultTempUnitString = "°C";

				// Write GUI start message
				RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Temperature Measurement Unit Changed To: Celsius.", _StatusMessageType_Normal);

			break;

			// Fahrenheit button
			case 2:

				// Update the button border color
				GlobalVariables::TempUnitButtons[0]->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);
				GlobalVariables::TempUnitButtons[1]->FlatAppearance->BorderColor = System::Drawing::Color::Lime;
				GlobalVariables::TempUnitButtons[2]->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

				// Update the scaling factor of the temperature unit from Celsius
				TemperatureUnitScaleFactor = 1.8;
				// Update the offset value of the temperature unit from Celsius
				TemperatureUnitOffsetFactor = 32.0;

				// Update the temp unit status old state
				TempUnitOldstate = TempUnitState;
				// Update the temperature unit status value
				TempUnitState = 2;

				// Update the default temperature unit string
				GlobalVariables::DefaultTempUnitString = "°F";

				// Write GUI start message
				RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Temperature Measurement Unit Changed To: Fahrenheit.", _StatusMessageType_Normal);

			break;

			// Kelvin button
			case 3:

				// Update the button border color
				GlobalVariables::TempUnitButtons[0]->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);
				GlobalVariables::TempUnitButtons[1]->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);
				GlobalVariables::TempUnitButtons[2]->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

				// Update the scaling factor of the temperature unit from Celsius
				TemperatureUnitScaleFactor = 1.0;
				// Update the offset value of the temperature unit from Celsius
				TemperatureUnitOffsetFactor = 273.15;

				// Update the temp unit status old state
				TempUnitOldstate = TempUnitState;
				// Update the temperature unit status value
				TempUnitState = 3;

				// Update the default temperature unit string
				GlobalVariables::DefaultTempUnitString = "K";

				// Write GUI start message
				RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Temperature Measurement Unit Changed To: Kelvin.", _StatusMessageType_Normal);

			break;

		}

		// --------------- Update GUI Elements To The Selected Temperature Unit --------------- //

		// ----- Camera Configuration Panel ----->

		// Update the maximum and minimum limits of the NumericUpDowns of the camera configuration panel
		RMH_ThermalViewer_SetCameraConfigUpDownRanges(TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor);

		// Update the parameter values of the camera configuration NumericUpDowns
		RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[1], IRCamera.AmbientTemperatureSetting, TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, _IRThermalCameraDefault_AmbientTemperatureValue);
		RMH_Winforms_NumericUpDown_ChangeNumber(GlobalVariables::CameraConfigNumericUpDowns[2], IRCamera.ReflectedTemperatureSetting, TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, _IRThermalCameraDefault_ReflectedTemperatureValue);

		// Update the temperature unit string of the labels of the camera configuration panel
		GlobalVariables::CameraConfigLabels[0]->Text = "Temperature Correction [" + GlobalVariables::DefaultTempUnitString + "]:";
		GlobalVariables::CameraConfigLabels[1]->Text = "Ambient Temperature [" + GlobalVariables::DefaultTempUnitString + "]:";
		GlobalVariables::CameraConfigLabels[2]->Text = "Reflected Temperature [" + GlobalVariables::DefaultTempUnitString + "]:";

		// ----- Video PlayBack Controls Panel ----->

		// Update only if the video playback form is open
		if (VideoPlaybackControlsFormIsOpenFlag == true) {

			// Update the temperature unit string of the video playback controls labels
			GlobalVariables::VideoPlaybackTempCorrectionLabel->Text = RMH_Conversion_FloatToSystemString(IRCamera.TemperatureCorrectionSetting) + " " + GlobalVariables::DefaultTempUnitString;
			GlobalVariables::VideoPlaybackAmbientTempLabel->Text = RMH_Conversion_FloatToSystemString(IRCamera.AmbientTemperatureSetting * TemperatureUnitScaleFactor + TemperatureUnitOffsetFactor) + " " + GlobalVariables::DefaultTempUnitString;
			GlobalVariables::VideoPlaybackReflectedTempLabel->Text = RMH_Conversion_FloatToSystemString(IRCamera.ReflectedTemperatureSetting * TemperatureUnitScaleFactor + TemperatureUnitOffsetFactor) + " " + GlobalVariables::DefaultTempUnitString;

		}

		// ------ Live View Statistics Window ------->
		
		// Reset the maximum peak value
		MaxPeakTemperature = 0;
		// Reset the minimum peak value
		MinPeakTemperature = 2000.0;

		// Update the maximum drift temperature label in the calibration settings menu
		GlobalVariables::GlobalMaxTempDriftSetPountLabel->Text = "Maximum Drift Temperature [" + GlobalVariables::DefaultTempUnitString + "]:";

		// --------------------------------------------------------------------------------- //

	}

}

// ----------------------- Temperature Tracking Handling Routines ------------------------ //

void RMH_ThermalViewer_ReadMaxMinCentTemperatures() {

	// This routine reads the maximum, minimum and center temperatures 

	// Read the maximum, minimum and center temperatures and compensate for the selected temperature unit
	MaximumTemperature = (RMH_IRThermalCamera_ReadPixelTemperature(&IRCamera, IRCamera.Tmax_Tmp_Raw, IRCamera.ThermalCameraSupportPool) * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;
	MinimumTemperature = (RMH_IRThermalCamera_ReadPixelTemperature(&IRCamera, IRCamera.Tmin_Tmp_Raw, IRCamera.ThermalCameraSupportPool) * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;
	CenterTemperature = (RMH_IRThermalCamera_ReadPixelTemperature(&IRCamera, IRCamera.Center_Tmp_Raw, IRCamera.ThermalCameraSupportPool) * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;

	// Calculate/convert the raw average thermal frame data value to an actual temperature
	AverageTemperature = (RMH_IRThermalCamera_ReadPixelTemperature(&IRCamera, IRCamera.Tavg_Tmp_Raw, IRCamera.ThermalCameraSupportPool) * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;

}

void RMH_ThermalViewer_FormatMaximumTemperatureLabel() {

	// This routine formats an associated label for rendering on the live view

	// Format the maximum temperature label for live view rendering
	GlobalVariables::MaximumTempLabel = "Max: " + MaximumTemperature.ToString(GlobalVariables::TemperaturePrecision) + " " + GlobalVariables::DefaultTempUnitString;

}

void RMH_ThermalViewer_FormatMinimumTemperatureLabel() {

	// This routine formats an associated label for rendering on the live view

	// Format the minimum temperature label for live view rendering
	GlobalVariables::MinimumTempLabel = "Min: " + MinimumTemperature.ToString(GlobalVariables::TemperaturePrecision) + " " + GlobalVariables::DefaultTempUnitString;

}

void RMH_ThermalViewer_FormatCenterTemperatureLabel() {

	// This routine formats an associated label for rendering on the live view

	// Format the center temperature label for live view rendering
	GlobalVariables::CenterTempLabel = "Center: " + CenterTemperature.ToString(GlobalVariables::TemperaturePrecision) + " " + GlobalVariables::DefaultTempUnitString;

}

void RMH_ThermalViewer_ReadAndFormatMouseCursorTempAndLabel() {

	// This routine reads and formats an associated label for the mouse cursor label rendering on the live view

	// Read the mouse cursor temperature and compensate for the selected temperature unit
	CursorTemperature = (RMH_IRThermalCamera_ReadFramePixelTemperature(&IRCamera, &FrameThermalDataRaw[0], LiveViewCursorTrackPos.CursorXPos, LiveViewCursorTrackPos.CursorYPos, IRCamera.ThermalCameraSupportPool) * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;

	// Format the mouse cursor temperature label for live view rendering
	GlobalVariables::MouseCursorTempLabel = "Temp: " + CursorTemperature.ToString(GlobalVariables::TemperaturePrecision) + " " + GlobalVariables::DefaultTempUnitString;

}

void RMH_ThermalViewer_ReadAndFormatROITempAndLabels() {

	// This routine reads the active ROI maximum and minimum temperatures and formats the associated label strings for rendering

	// Read the temporary array data and sort the kernel array
	unsigned short Renderindex = 0;

	// Read the temperature and format the labels for all active ROIs
	for (unsigned int i = 0; i < NumOfActiveLiveViewROIs; i++) {

		// Read the render order index
		Renderindex = ActiveROIRenderingOrder[i];

		// Read the active ROI maximum and minimum temperature - as well as the raw pixel values of the ROI area
		ROIAreaPixelValues[Renderindex] = RMH_IRThermalCamera_ReadROIAreaPixelInfoInsideFrameArea(&IRCamera,
			&FrameThermalDataRaw[0], IRCamera.FrameWidth,
			ROIRectanglePositions[Renderindex].RectangleX0Pos,
			ROIRectanglePositions[Renderindex].RectangleY0Pos,
			ROIRectanglePositions[Renderindex].RectangleWidth,
			ROIRectanglePositions[Renderindex].RectangleHeight,
			ROIxReturnAreaRawPixelValsFlags[Renderindex], &ROIxAreaRawPixelValues[0], 
			IRCamera.ThermalCameraSupportPool);

		// Compensate for the selected temperature unit
		ROIAreaPixelValues[Renderindex].MaxValue = (ROIAreaPixelValues[Renderindex].MaxValue * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;
		ROIAreaPixelValues[Renderindex].MinValue = (ROIAreaPixelValues[Renderindex].MinValue * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;
		ROIAreaPixelValues[Renderindex].AvgValue = (ROIAreaPixelValues[Renderindex].AvgValue * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;

		// Format the ROI maximum and minimum temperature label for live view rendering
		GlobalVariables::ROIMaxTempLabels[Renderindex] = "Max: " + ROIAreaPixelValues[Renderindex].MaxValue.ToString(GlobalVariables::TemperaturePrecision) + " " + GlobalVariables::DefaultTempUnitString;
		GlobalVariables::ROIMinTempLabels[Renderindex] = "Min: " + ROIAreaPixelValues[Renderindex].MinValue.ToString(GlobalVariables::TemperaturePrecision) + " " + GlobalVariables::DefaultTempUnitString;

	}

	// Is live view split view enabled
	if (LiveViewSplitViewEnableFlag == true) {

		// Read the zoom ROI maximum and minimum temperature - as well as the raw pixel values of the ROI area
		ZoomROIAreaPixelValues = RMH_IRThermalCamera_ReadROIAreaPixelInfoInsideFrameArea(&IRCamera,
			&FrameThermalDataRaw[0], IRCamera.FrameWidth,
			ZoomROIRectanglePositions.RectangleX0Pos,
			ZoomROIRectanglePositions.RectangleY0Pos,
			ZoomROIRectanglePositions.RectangleWidth,
			ZoomROIRectanglePositions.RectangleHeight,
			true, &ZoomROIxAreaRawPixelValues[0],
			IRCamera.ThermalCameraSupportPool);

		// Compensate for the selected temperature unit
		ZoomROIAreaPixelValues.MaxValue = (ZoomROIAreaPixelValues.MaxValue * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;
		ZoomROIAreaPixelValues.MinValue = (ZoomROIAreaPixelValues.MinValue * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;
		ZoomROIAreaPixelValues.AvgValue = (ZoomROIAreaPixelValues.AvgValue * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;

		// Format the zoom ROI maximum and minimum temperature label for live view rendering
		GlobalVariables::ZoomROIMaxTempLabels = "Max: " + ZoomROIAreaPixelValues.MaxValue.ToString(GlobalVariables::TemperaturePrecision) + " " + GlobalVariables::DefaultTempUnitString;
		GlobalVariables::ZoomROIMinTempLabels = "Min: " + ZoomROIAreaPixelValues.MinValue.ToString(GlobalVariables::TemperaturePrecision) + " " + GlobalVariables::DefaultTempUnitString;

	}

}

void RMH_ThermalViewer_ReadAndFormatTempMeasurementsAndLabels() {

	// This routine reads the active ROI maximum and minimum temperatures and formats the associated label strings for rendering

	// Read the temporary array data and sort the kernel array
	unsigned short Renderindex = 0;

	// Read the temperatures and format the labels for all active temperature measurements
	for (unsigned int i = 0; i < NumOfActiveLiveViewTempMeas; i++) {

		// Read the render order index
		Renderindex = ActiveTempMeasRenderingOrder[i];

		// Read the temperature of the active temperature measurement
		TempMeasurementValues[Renderindex] = RMH_IRThermalCamera_ReadFramePixelTemperature(&IRCamera, &FrameThermalDataRaw[0],
			TempMeasPositions[Renderindex].CrosshairX0Pos, TempMeasPositions[Renderindex].CrosshairY0Pos, IRCamera.ThermalCameraSupportPool);

		// Compensate for the selected temperature unit
		TempMeasurementValues[Renderindex] = (TempMeasurementValues[Renderindex] * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;

		// Format the temperature measurement label string for live view rendering
		GlobalVariables::TempMeasurementsLabels[Renderindex] = TempMeasurementValues[Renderindex].ToString(GlobalVariables::TemperaturePrecision) + " " + GlobalVariables::DefaultTempUnitString;

	}

}

void RMH_ThermalViewer_ReadAndFormatLinesMaxMinAvgTempsAndLabels() {

	// This routine reads the maximum, minimum and average temperatures of the active lines and formats the associated label strings for rendering

	// Read the temporary array data and sort the kernel array
	double LineTempValue = 0.0;
	unsigned short Renderindex = 0;
	double LineMaximumTemperature = 0.0;
	double LineMinimumTemperature = 0.0;
	double LineAverageTemperature = 0.0;
	unsigned short TempLinesPositionsXCordinates = 0;
	unsigned short TempLinesPositionsYCordinates = 0;

	// Read the native height, width and aspect ratio parameters of the live view images
	LiveViewNativeImageWidth = GlobalVariables::OpenGLRender->RMH_LiveView_GetNativeImageWidth();
	LiveViewNativeImageHeight = GlobalVariables::OpenGLRender->RMH_LiveView_GetNativeImageHeight();
	LiveViewNativeImageAspectRatio = GlobalVariables::OpenGLRender->RMH_LiveView_GetNativeImageAspectRatio();

	// Read the temperatures and format the labels for all active temperature lines
	for (unsigned int i = 0; i < NumOfActiveLiveViewLines; i++) {

		// Read the render order index
		Renderindex = ActiveTempLineRenderingOrder[i];

		// Set the maximum and minimum values to the absolute max/min
		LineMaximumTemperature = -10000;
		LineMinimumTemperature = 10000;

		// Average temperature value of the line
		LineAverageTemperature = 0.0;

		// Read the maximum and minimum temperatures of the temperature line
		for (unsigned int j = 0; j < TempLinesPositions[Renderindex].LinePixelLength; j++) {

			// Check the live view rotation setting
			if (GlobalVariables::OpenGLRender->RMH_LiveView_GetRotation() == 0) {

				// Read the X/Y position coordinates of the temperature lines
				TempLinesPositionsXCordinates = TempLinesPositions[Renderindex].LineXCordinates[j];
				TempLinesPositionsYCordinates = TempLinesPositions[Renderindex].LineYCordinates[j];

			}
			if (GlobalVariables::OpenGLRender->RMH_LiveView_GetRotation() == 90) {

				// Read the X/Y position coordinates of the temperature lines
				TempLinesPositionsXCordinates = LiveViewNativeImageWidth - TempLinesPositions[Renderindex].LineYCordinates[j] * LiveViewNativeImageAspectRatio;
				TempLinesPositionsYCordinates = TempLinesPositions[Renderindex].LineXCordinates[j] / LiveViewNativeImageAspectRatio;
	
			}
			if (GlobalVariables::OpenGLRender->RMH_LiveView_GetRotation() == 180) {

				// Read the X/Y position coordinates of the temperature lines
				TempLinesPositionsXCordinates = LiveViewNativeImageWidth - TempLinesPositions[Renderindex].LineXCordinates[j];
				TempLinesPositionsYCordinates = LiveViewNativeImageHeight - TempLinesPositions[Renderindex].LineYCordinates[j];
	
			}
			if (GlobalVariables::OpenGLRender->RMH_LiveView_GetRotation() == 270) {

				// Read the X/Y position coordinates of the temperature lines
				TempLinesPositionsXCordinates = TempLinesPositions[Renderindex].LineYCordinates[j] * LiveViewNativeImageAspectRatio;
				TempLinesPositionsYCordinates = LiveViewNativeImageHeight - TempLinesPositions[Renderindex].LineXCordinates[j] / LiveViewNativeImageAspectRatio;
	
			}

			// Read the temperature value from the X/Y coordinates of the line
			LineTempValue = RMH_IRThermalCamera_ReadFramePixelTemperature(&IRCamera, &FrameThermalDataRaw[0], TempLinesPositionsXCordinates, TempLinesPositionsYCordinates, IRCamera.ThermalCameraSupportPool);

			// Store the temperature values of the line
			TempLinesTemperatureValues[Renderindex][j] = (LineTempValue * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;

			// Check for the maximum temperature
			if (LineTempValue > LineMaximumTemperature) {

				// Update the maximum temperature value
				LineMaximumTemperature = LineTempValue;

				// Store the frame X/Y coordinates of the maximum temperature
				TempLinesMaxTempValueXCoordinate[Renderindex] = TempLinesPositions[Renderindex].LineXCordinates[j];
				TempLinesMaxTempValueYCoordinate[Renderindex] = TempLinesPositions[Renderindex].LineYCordinates[j];

			}

			// Check for the maximum temperature
			if (LineTempValue < LineMinimumTemperature) {

				// Update the minimum temperature value
				LineMinimumTemperature = LineTempValue;

				// Store the frame X/Y coordinates of the minimum temperature
				TempLinesMinTempValueXCoordinate[Renderindex] = TempLinesPositions[Renderindex].LineXCordinates[j];
				TempLinesMinTempValueYCoordinate[Renderindex] = TempLinesPositions[Renderindex].LineYCordinates[j];

			}

			// Accumulate the sum of the temperatures of all line pixel values
			LineAverageTemperature = LineAverageTemperature + LineTempValue;

		}

		// Calculate the average line temperature
		LineAverageTemperature = LineAverageTemperature / (double)(TempLinesPositions[Renderindex].LinePixelLength);

		// Compensate for the selected temperature unit
		LineMaximumTemperature = (LineMaximumTemperature * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;
		LineMinimumTemperature = (LineMinimumTemperature * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;
		LineAverageTemperature = (LineAverageTemperature * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;

		// Store the maximum, minimum and average temperatures read in the global array
		TempLinesMaxTempValues[Renderindex] = LineMaximumTemperature;
		TempLinesMinTempValues[Renderindex] = LineMinimumTemperature;
		TempLinesAvgTempValues[Renderindex] = LineAverageTemperature;

		// Format the temperature measurement label string for live view rendering
		GlobalVariables::TempLinesMaxLabels[Renderindex] = "Max: " + TempLinesMaxTempValues[Renderindex].ToString(GlobalVariables::TemperaturePrecision) + " " + GlobalVariables::DefaultTempUnitString;
		GlobalVariables::TempLinesMinLabels[Renderindex] = "Min: " + TempLinesMinTempValues[Renderindex].ToString(GlobalVariables::TemperaturePrecision) + " " + GlobalVariables::DefaultTempUnitString;

	}

}

void RMH_ThermalViewer_ToggleMaximumTempTracking() {

	// This routine enables or disables live view maximum temperature tracking

	// Toggle the max temp tracking enable flag
	MaxTempTrackingEnableFlag = !MaxTempTrackingEnableFlag;

	// Should the dual color palette be enabled or disabled
	if (MaxTempTrackingEnableFlag == true) {

		// Update the button border color
		GlobalVariables::GlobalMaxTempTrackButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Reset the button border color
		GlobalVariables::GlobalMaxTempTrackButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	}

	// Update the button graphic
	GlobalVariables::GlobalMaxTempTrackButton->Refresh();

}

void RMH_ThermalViewer_ToggleMinimumTempTracking() {

	// This routine enables or disables live view minimum temperature tracking

	// Toggle the min temp tracking enable flag
	MinTempTrackingEnableFlag = !MinTempTrackingEnableFlag;

	// Should the dual color palette be enabled or disabled
	if (MinTempTrackingEnableFlag == true) {

		// Update the button border color
		GlobalVariables::GlobalMinTempTrackButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Reset the button border color
		GlobalVariables::GlobalMinTempTrackButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	}

	// Update the button graphic
	GlobalVariables::GlobalMinTempTrackButton->Refresh();

}

void RMH_ThermalViewer_ToggleCenterTempTracking() {

	// This routine enables or disables live view center temperature tracking

	// Toggle the center temp tracking enable flag
	CenterTempTrackingEnableFlag = !CenterTempTrackingEnableFlag;

	// Should the dual color palette be enabled or disabled
	if (CenterTempTrackingEnableFlag == true) {

		// Update the button border color
		GlobalVariables::GlobalCenterTempTrackButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Reset the button border color
		GlobalVariables::GlobalCenterTempTrackButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	}

	// Update the button graphic
	GlobalVariables::GlobalCenterTempTrackButton->Refresh();

}

void RMH_ThermalViewer_ToggleMouseCursorTempTracking() {
	
	// This routine enables or disables mouse cursor temperature tracking

	// Toggle the center temp tracking enable flag
	CursorTempTrackEnableFlag = !CursorTempTrackEnableFlag;

	// Should the dual color palette be enabled or disabled
	if (CursorTempTrackEnableFlag == true) {

		// Update the button border color
		GlobalVariables::GlobalCursorTempTrackButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Reset the button border color
		GlobalVariables::GlobalCursorTempTrackButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	}

	// Enable or disable mouse cursor temperature tracking
	GlobalVariables::OpenGLRender->RMH_OpenGL_EnableMouseCursorTrackingWLabel(CursorTempTrackEnableFlag);

	// Update the button graphic
	GlobalVariables::GlobalCursorTempTrackButton->Refresh();

}

// --------------------- Live View Statistics Data Handling Routines ---------------------- //

void RMH_ThermalViewer_CalLiveViewStatisticsData() {

	// This routine calculates the data of the live view statistics window.

	// Calculate the temperature drift of the thermal camera since the last calibration
	SensorTemperatureCalDrift = CurrentCalDetectorTemperature - IRCamera.temp_fpa;

	// Check whether the live view statistics window is open
	if (LiveViewStatisticsWindowIsShownFlag == true) {

		// Calculate the live view "span" (max - min) temperature
		TemperatureSpan = MaximumTemperature - MinimumTemperature;
		// Calculate how much of the current temperature range of the thermal camera is used (0 - 14-bit = 0% - 100%)
		ThermalCameraRangeUsage = ((double)IRCamera.Tmax_Tmp_Raw / 16383.0) * 100.0;

		// Calculate the sensor drift error of the thermal camera (Tdrift / (Min - Max))
		SensorDriftError = (SensorTemperatureCalDrift / (MinimumTemperature - MaximumTemperature)) * 100.0;

		// Has the maximum temperature become higher
		if (MaximumTemperature > MaxPeakTemperature) {

			// Store the latest highest temperature measurement
			MaxPeakTemperature = MaximumTemperature;

		}

		// Has the minimum temperature become lower
		if (MinimumTemperature < MinPeakTemperature) {

			// Store the latest lowest temperature measurement
			MinPeakTemperature = MinimumTemperature;

		}

	}

}

void RMH_ThermalViewer_UpdateAndFormatLiveViewStatisticsLabels() {

	// This routine calculates the live view statistics data, and updates and formats the statistics labels

	// Check whether the live view statistics window is open
	if (LiveViewStatisticsWindowIsShownFlag == true) {

		// Accumulate the sum of the camera frame rate read
		IRCamera.CameraFrameRateSum = IRCamera.CameraFrameRateSum + RMH_IRThermalCamera_ReadCameraFPS();

		// Increment the camera frame rate counter variable
		IRCamera.CameraFrameRateSumCounter = IRCamera.CameraFrameRateSumCounter + 1;

		// If the camera frame rate sum read has accumulated enough measurements
		if (IRCamera.CameraFrameRateSumCounter >= (unsigned int)IRCamera.FrameRate) {

			// Calculate the average frame rate of the camera
			IRCamera.CameraAverageFrameRate = IRCamera.CameraFrameRateSum / 20;

			// Reset the camera frame rate sum read
			IRCamera.CameraFrameRateSum = 0;
			// Reset the camera frame rate counter variable
			IRCamera.CameraFrameRateSumCounter = 0;

			// Update the FPS label of the live view statistics window
			GlobalVariables::GlobalFrameRateLabel->Text = IRCamera.CameraAverageFrameRate.ToString("F2") + " FPS";

		}

		// Update the "Captured frames" label of the live view statistics window
		GlobalVariables::GlobalNumberOfFramesLabel->Text = IRCamera.NumbOfCapturedFrames.ToString();
		// Update the "Temperature span" label of the live view statistics window
		GlobalVariables::GlobalSpanLabel->Text = TemperatureSpan.ToString(GlobalVariables::TemperaturePrecision) + " " + GlobalVariables::DefaultTempUnitString;;
		// Update the "Average temperature" label of the live view statistics window
		GlobalVariables::GlobalAverageLabel->Text = AverageTemperature.ToString(GlobalVariables::TemperaturePrecision) + " " + GlobalVariables::DefaultTempUnitString;
		// Update the "Range Usage" label of the live view statistics window
		GlobalVariables::GlobalRangeUsageLabel->Text = ThermalCameraRangeUsage.ToString("F2") + "%";
		// Update the "Drift" label of the live view statistics window
		GlobalVariables::GlobalDriftLabel->Text = (SensorTemperatureCalDrift * TemperatureUnitScaleFactor).ToString("F5") + " " + GlobalVariables::DefaultTempUnitString;
		// Update the "Drift Error" label of the live view statistics window
		GlobalVariables::GlobalDriftErrorLabel->Text = SensorDriftError.ToString("F5") + "%";
		// Update the "Max Peak" label of the live view statistics window
		GlobalVariables::GlobalMaxPeakLabel->Text = MaxPeakTemperature.ToString(GlobalVariables::TemperaturePrecision) + " " + GlobalVariables::DefaultTempUnitString;
		// Update the "Min Peak" label of the live view statistics window
		GlobalVariables::GlobalMinPeakLabel->Text = MinPeakTemperature.ToString(GlobalVariables::TemperaturePrecision) + " " + GlobalVariables::DefaultTempUnitString;

	}

}

// ------------------ Fixed Temperature Label Tracking Handling Routines ------------------ //

void RMH_ThermalViewer_UpdateTempMeasurementsRenderingOrder() {

	// This routine stores the positions of the enabled temperature measurement labels in an array
	// which defines the later rendering order

	// Read the temporary array data and sort the kernel array
	unsigned int ActiveTempMeasOrderIndex = 0;

	// Loop up to and including the maximum allowed number of temperature measurement labels
	for (unsigned int i = 0; i < _MaxNumberOfMovableCrosshairs; i++) {

		// If the active temperature measurement label read is enabled
		if (ActiveTempMeasEnableFlags[i] == true) {

			// Store the indices of the enabled temp measurement labels in the rendering order array
			ActiveTempMeasRenderingOrder[ActiveTempMeasOrderIndex] = i;

			// Increment the local order index counter variable
			ActiveTempMeasOrderIndex = ActiveTempMeasOrderIndex + 1;

		}

	}

}

void RMH_ThermalViewer_AddTemperatureMeasurementToLiveView() {

	// This routine enables a temperature measurement label for the live view stream

	// Read the temporary array data and sort the kernel array
	unsigned int ActiveTempMeasEnableIndex = 0;

	// If the maximum number of active temperature measurements has been reached
	if (NumOfActiveLiveViewTempMeas < _MaxNumberOfMovableCrosshairs) {

		// Loop up to and including the maximum allowed number of crosshair labels
		for (unsigned int i = 0; i < _MaxNumberOfMovableCrosshairs; i++) {

			// Which temperature measurements are not active
			if (ActiveTempMeasEnableFlags[i] == false) {

				// Read the index position of the most recently deleted temperature measurement
				ActiveTempMeasEnableIndex = i;

				// Update the ROI enable flag array position
				ActiveTempMeasEnableFlags[ActiveTempMeasEnableIndex] = true;

				// Break the for loop
				break;

			}

		}

		// Update the rendering order of the temperature measurements
		RMH_ThermalViewer_UpdateTempMeasurementsRenderingOrder();

		// Enable the associated ROI sub context menu drop-down list item 
		GlobalVariables::GlobaldeleteTempLabelToolStripMenuItem->DropDownItems[ActiveTempMeasEnableIndex]->Enabled = true;

		// Increment the number of active temperature measurements
		NumOfActiveLiveViewTempMeas = NumOfActiveLiveViewTempMeas + 1;

		// Update the button border color
		GlobalVariables::GlobalAddTempMeasButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Update the button border color
		GlobalVariables::GlobalAddTempMeasButton->FlatAppearance->BorderColor = System::Drawing::Color::Magenta;

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Maximum Number Of Temperature Measurements Reached!", _StatusMessageType_Warning);

	}

}

void RMH_ThermalViewer_DeleteTemperatureMeasurementFromLiveView(System::Object^ sender) {

	// This routine removes a temperature measurement from the rendering list of the live view stream

	// Cast the sender object as a WinForms ToolStrip object
	System::Windows::Forms::ToolStripMenuItem^ TempMeasIndex = (System::Windows::Forms::ToolStripMenuItem^)sender;

	// Read the sub context menu identification tag
	unsigned int TempMeasIndexTag = Convert::ToInt32(TempMeasIndex->Tag);

	// Check whether there are temperature measurements to delete
	if (NumOfActiveLiveViewTempMeas > 0) {

		// Disable the associated temperature measurement sub context menu drop-down list item 
		GlobalVariables::GlobaldeleteTempLabelToolStripMenuItem->DropDownItems[TempMeasIndexTag]->Enabled = false;

		// Decrement the number of active temperature measurements
		NumOfActiveLiveViewTempMeas = NumOfActiveLiveViewTempMeas - 1;

		// If the last temperature measurement has been deleted
		if (NumOfActiveLiveViewTempMeas <= 0) {
			// Reset the button border color
			GlobalVariables::GlobalAddTempMeasButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);
		}
		else {
			// Update the button border color
			GlobalVariables::GlobalAddTempMeasButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;
		}

		// Reset the enable flag of the associated temperature measurement tag
		ActiveTempMeasEnableFlags[TempMeasIndexTag] = false;

		// Update the rendering order of the temperature measurements
		RMH_ThermalViewer_UpdateTempMeasurementsRenderingOrder();

	}

}

void RMH_ThermalViewer_DeleteAllTemperatureMeasurementFromLiveView() {

	// This routine deletes all active temperature measurements from the live view stream

	// Loop up to and including the maximum allowed number of temperature measurements
	for (unsigned int i = 0; i < _MaxNumberOfMovableCrosshairs; i++) {

		// Check the active temperature measurements
		if (ActiveTempMeasEnableFlags[i] == true) {

			// Disable the associated temperature measurement sub context menu drop-down list item 
			GlobalVariables::GlobaldeleteTempLabelToolStripMenuItem->DropDownItems[i]->Enabled = false;

			// Decrement the number of active temperature measurements
			NumOfActiveLiveViewTempMeas = NumOfActiveLiveViewTempMeas - 1;

			// Reset the enable flag of the associated temperature measurement tag
			ActiveTempMeasEnableFlags[i] = false;

		}

	}

	// Reset the button border color
	GlobalVariables::GlobalAddTempMeasButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	// Update the rendering order of the temperature measurements
	RMH_ThermalViewer_UpdateTempMeasurementsRenderingOrder();

}

// --------------------- ROI Temperature Tracking Handling Routines ---------------------- //

void RMH_ThermalViewer_UpdateROIRenderingOrder() {

	// This routine stores the positions of the enabled ROIs in an array
    // which defines the later rendering order
	
	// Read the temporary array data and sort the kernel array
	unsigned int ActiveROIOrderIndex = 0;

	// Loop up to and including the maximum allowed number of ROI rectangles
	for (unsigned int i = 0; i < _MaxNumberOfMovableRectangles; i++) {

		// If the active ROI flag read is enabled
		if (ActiveROIEnableFlags[i] == true) {

			// Store the indices of the enabled ROIs in the ROI rendering order array
			ActiveROIRenderingOrder[ActiveROIOrderIndex] = i;

			// Increment the local order index counter variable
			ActiveROIOrderIndex = ActiveROIOrderIndex + 1;

		}

	}

}

void RMH_ThermalViewer_AddRegionOfInterestBoxToLiveView() {

	// This routine enables an ROI for rendering on the live view stream

	// Read the temporary array data and sort the kernel array
	unsigned int ActiveROIEnableIndex = 0;

	// If the maximum number of active ROIs (minus the color palette ROI) has been reached - 2 = (color palette ROI + zoom ROI)
	if (NumOfActiveLiveViewROIs < _MaxNumberOfMovableRectangles - _NumberOfNonMainLiveViewROIs) {

		// Loop up to and including the maximum allowed number of ROI rectangles
		for (unsigned int i = 0; i < _MaxNumberOfMovableRectangles; i++) {

			// Which ROIs are not active
			if (ActiveROIEnableFlags[i] == false) {

				// Read the index position of the most recently deleted ROI
				ActiveROIEnableIndex = i;

				// Update the ROI enable flag array position
				ActiveROIEnableFlags[ActiveROIEnableIndex] = true;

				// Break the for loop
				break;

			}

		}

		// Update the rendering order of the ROIs
		RMH_ThermalViewer_UpdateROIRenderingOrder();

		// Enable the associated ROI sub context menu drop-down list item 
		GlobalVariables::GlobaldeleteROIToolStripMenuItem->DropDownItems[ActiveROIEnableIndex]->Enabled = true;
		GlobalVariables::GlobalhistogramSourceToolStripMenuItem->DropDownItems[ActiveROIEnableIndex + 5]->Enabled = true;

		// Increment the number of active ROIs
		NumOfActiveLiveViewROIs = NumOfActiveLiveViewROIs + 1;

		// Update the button border color
		GlobalVariables::GlobalAddROIMeasButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Update the button border color
		GlobalVariables::GlobalAddROIMeasButton->FlatAppearance->BorderColor = System::Drawing::Color::Magenta;

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Maximum Number Of ROI Reached!", _StatusMessageType_Warning);

	}

}

void RMH_ThermalViewer_DeleteRegionOfInterestBoxFromLiveView(System::Object^ sender) {

	// This routine removes an ROI from the rendering list of the live view stream

	// Cast the sender object as a WinForms ToolStrip object
	System::Windows::Forms::ToolStripMenuItem^ ROIIndex = (System::Windows::Forms::ToolStripMenuItem^)sender;

	// Read the sub context menu identification tag
	unsigned int ROIIndexTag = Convert::ToInt32(ROIIndex->Tag);

	// Check whether there are ROIs to delete
	if (NumOfActiveLiveViewROIs > 0) {

		// Disable the associated ROI sub context menu drop-down list item 
		GlobalVariables::GlobaldeleteROIToolStripMenuItem->DropDownItems[ROIIndexTag]->Enabled = false;
		GlobalVariables::GlobalhistogramSourceToolStripMenuItem->DropDownItems[ROIIndexTag + 5]->Enabled = false;

		// Decrement the number of active ROIs
		NumOfActiveLiveViewROIs = NumOfActiveLiveViewROIs - 1;

		// If the last ROI has been deleted
		if (NumOfActiveLiveViewROIs <= 0) {
			// Reset the button border color
			GlobalVariables::GlobalAddROIMeasButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);
		}
		else {
			// Update the button border color
			GlobalVariables::GlobalAddROIMeasButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;
		}

		// Reset the enable flag of the associated ROI tag
		ActiveROIEnableFlags[ROIIndexTag] = false;

		// Update the rendering order of the ROIs
		RMH_ThermalViewer_UpdateROIRenderingOrder();

	}

}

void RMH_ThermalViewer_DeleteAllRegionOfInterestBoxFromLiveView() {

	// This routine deletes all active ROIs from the live view stream

	// Loop up to and including the maximum allowed number of ROI rectangles
	for (unsigned int i = 0; i < _MaxNumberOfMovableRectangles; i++) {

		// Check the active ROIs
		if (ActiveROIEnableFlags[i] == true) {

			// Disable the associated ROI sub context menu drop-down list item 
			GlobalVariables::GlobaldeleteROIToolStripMenuItem->DropDownItems[i]->Enabled = false;
			GlobalVariables::GlobalhistogramSourceToolStripMenuItem->DropDownItems[i + 5]->Enabled = false;

			// Decrement the number of active ROIs
			NumOfActiveLiveViewROIs = NumOfActiveLiveViewROIs - 1;

			// Reset the enable flag of the associated ROI tag
			ActiveROIEnableFlags[i] = false;

		}

	}

	// Reset the button border color
	GlobalVariables::GlobalAddROIMeasButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	// Update the rendering order of the ROIs
	RMH_ThermalViewer_UpdateROIRenderingOrder();

}

// --------------------- Temperature Line Tracking Handling Routines --------------------- //

void RMH_ThermalViewer_UpdateTempLinesRenderingOrder() {

	// This routine stores the positions of the enabled temperature lines in an array
	// which defines the later rendering order

	// Read the temporary array data and sort the kernel array
	unsigned int ActiveLinesOrderIndex = 0;

	// Loop up to and including the maximum allowed number of lines
	for (unsigned int i = 0; i < _MaxNumberOfMovableLines; i++) {

		// If the active line read is enabled
		if (ActiveTempLineEnableFlags[i] == true) {

			// Store the indices of the enabled lines in the rendering order array
			ActiveTempLineRenderingOrder[ActiveLinesOrderIndex] = i;

			// Increment the local order index counter variable
			ActiveLinesOrderIndex = ActiveLinesOrderIndex + 1;

		}

	}

}

void RMH_ThermalViewer_AddTemperatureLineToLiveView() {

	// This routine enables a temperature line for rendering on the live view stream

	// Read the temporary array data and sort the kernel array
	unsigned int ActiveLineEnableIndex = 0;

	// If the maximum number of active temperature lines has been reached
	if (NumOfActiveLiveViewLines < _MaxNumberOfMovableLines) {

		// Loop up to and including the maximum allowed number of lines
		for (unsigned int i = 0; i < _MaxNumberOfMovableLines; i++) {

			// Which lines are not active
			if (ActiveTempLineEnableFlags[i] == false) {

				// Read the index position of the most recently deleted line
				ActiveLineEnableIndex = i;

				// Update the ROI enable flag array position
				ActiveTempLineEnableFlags[ActiveLineEnableIndex] = true;

				// Break the for loop
				break;

			}

		}

		// Update the rendering order of the lines
		RMH_ThermalViewer_UpdateTempLinesRenderingOrder();

		// Enable the associated label sub context menu drop-down list item 
		GlobalVariables::GlobaldeleteLineToolStripMenuItem->DropDownItems[ActiveLineEnableIndex]->Enabled = true;
		GlobalVariables::GlobalhistogramSourceToolStripMenuItem->DropDownItems[ActiveLineEnableIndex]->Enabled = true;

		// Increment the number of active lines
		NumOfActiveLiveViewLines = NumOfActiveLiveViewLines + 1;

		// Update the button border color
		GlobalVariables::GlobalAddTempSpecLineButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Update the button border color
		GlobalVariables::GlobalAddTempSpecLineButton->FlatAppearance->BorderColor = System::Drawing::Color::Magenta;

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Maximum Number Of Lines Reached!", _StatusMessageType_Warning);

	}

}

void RMH_ThermalViewer_DeleteTemperatureLineFromLiveView(System::Object^ sender) {

	// This routine removes a temperature line from the rendering list of the live view stream

	// Cast the sender object as a WinForms ToolStrip object
	System::Windows::Forms::ToolStripMenuItem^ LineIndex = (System::Windows::Forms::ToolStripMenuItem^)sender;

	// Read the sub context menu identification tag
	unsigned int LineIndexTag = Convert::ToInt32(LineIndex->Tag);

	// Check whether there are lines that can be deleted
	if (NumOfActiveLiveViewLines > 0) {

		// Disable the associated line sub context menu drop-down list item 
		GlobalVariables::GlobaldeleteLineToolStripMenuItem->DropDownItems[LineIndexTag]->Enabled = false;
		GlobalVariables::GlobalhistogramSourceToolStripMenuItem->DropDownItems[LineIndexTag]->Enabled = false;

		// Decrement the number of active lines
		NumOfActiveLiveViewLines = NumOfActiveLiveViewLines - 1;

		// If the last line has been deleted
		if (NumOfActiveLiveViewLines <= 0) {
			// Reset the button border color
			GlobalVariables::GlobalAddTempSpecLineButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);
		}
		else {
			// Update the button border color
			GlobalVariables::GlobalAddTempSpecLineButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;
		}

		// Reset the enable flag of the associated line tag
		ActiveTempLineEnableFlags[LineIndexTag] = false;

		// Update the rendering order of the lines
		RMH_ThermalViewer_UpdateTempLinesRenderingOrder();

	}

}

void RMH_ThermalViewer_DeleteAllTemperatureLinesFromLiveView() {

	// This routine deletes all active temperature lines from the live view stream

	// Loop up to and including the maximum allowed number of temperature lines
	for (unsigned int i = 0; i < _MaxNumberOfMovableLines; i++) {

		// Check the active temperature lines
		if (ActiveTempLineEnableFlags[i] == true) {

			// Disable the associated temperature line sub context menu drop-down list item 
			GlobalVariables::GlobaldeleteLineToolStripMenuItem->DropDownItems[i]->Enabled = false;
			GlobalVariables::GlobalhistogramSourceToolStripMenuItem->DropDownItems[i]->Enabled = false;

			// Decrement the number of active temperature lines
			NumOfActiveLiveViewLines = NumOfActiveLiveViewLines - 1;

			// Reset the enable flag of the associated line tag
			ActiveTempLineEnableFlags[i] = false;

		}

	}

	// Reset the button border color
	GlobalVariables::GlobalAddTempSpecLineButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	// Update the rendering order of the lines
	RMH_ThermalViewer_UpdateTempLinesRenderingOrder();

}

// ------------------------ Live View Histogram Handling Routines ------------------------ //

void RMH_ThermalViewer_EnableLiveViewHistogram() {

	// This routine enables the histogram feature of the live view stream for lines and frame data

	// Toggle live view histogram enable flag
	LiveViewHistogramEnableFlag = !LiveViewHistogramEnableFlag;

	// Should the live view histogram be enabled or disabled
	if (LiveViewHistogramEnableFlag == true) {

		// Update the button border color
		GlobalVariables::GlobalShowLineHistButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

		// Make the histogram panel visible
		GlobalVariables::GlobalLiveViewHistogramPanel->Visible = true;

	}
	else {

		// Reset the button border color
		GlobalVariables::GlobalShowLineHistButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

		// Make the histogram panel invisible
		GlobalVariables::GlobalLiveViewHistogramPanel->Visible = false;

	}

	// Update the button graphic
	GlobalVariables::GlobalShowLineHistButton->Refresh();

}

void RMH_ThermalViewer_ChangeHistoramDataSource(System::Object^ sender) {

	// This routine sets the data source of the histogram 
	// which can be either temperature lines, ROIs or the whole live view image

	// Cast the sender object as a WinForms ToolStrip object
	System::Windows::Forms::ToolStripMenuItem^ MenuIndex = (System::Windows::Forms::ToolStripMenuItem^)sender;

	// Read the sub context menu identification tag
	unsigned int MenuIndexTag = Convert::ToInt32(MenuIndex->Tag);

	// Update the histogram data source tag value
	HistogramDataSourceTag = (unsigned char)MenuIndexTag;

	// Loop up to and including the maximum number of ROIs
	for (unsigned int i = 0; i < _MaxNumberOfMovableRectangles - _NumberOfNonMainLiveViewROIs; i++) {

		// Disable reading of raw pixel data from all active ROIs
		ROIxReturnAreaRawPixelValsFlags[i] = false;

	}

	// If the selected histogram data source is one of the active ROIs
	if (HistogramDataSourceTag >= _MaxNumberOfMovableRectangles - _NumberOfNonMainLiveViewROIs) {

		// Enable reading of raw pixel data for the selected ROI
		ROIxReturnAreaRawPixelValsFlags[HistogramDataSourceTag - (_MaxNumberOfMovableRectangles - _NumberOfNonMainLiveViewROIs)] = true;

	}

}

// -------------- Save Full-Frame Temperature Data To CSV Handling Routines --------------- //

void RMH_ThermalViewer_UpdateFullFrameTemperatureCSVDataDelimiter() {

	// This routine updates which data delimiter is used when saving a full-frame temperature data CSV file

	// Read the temporary array data and sort the kernel array
	unsigned char DataDelimiterIndex = 0;

	// Read the selected data delimiter from the associated ComboBox
	DataDelimiterIndex = GlobalVariables::GlobalFullFrameTempDataCSVDelimiterCombiBox->SelectedIndex;

	// Store and update the CSV data delimiter read in the global variable
	SelectedFullFrameTempCSVDataDelimiterIndex = DataDelimiterIndex;

	// Which delimiter index has been selected
	switch (SelectedFullFrameTempCSVDataDelimiterIndex) {

		// Update the associated global delimiter string
		case _FullFrameTempCSVDataDelimiterIndex_Comma:		GlobalVariables::FullFrameDataCSVDelimiterString = ",";  break;
		case _FullFrameTempCSVDataDelimiterIndex_Semicolon: GlobalVariables::FullFrameDataCSVDelimiterString = ";";  break;
		case _FullFrameTempCSVDataDelimiterIndex_Colon:		GlobalVariables::FullFrameDataCSVDelimiterString = ":";  break;
		case _FullFrameTempCSVDataDelimiterIndex_Space:		GlobalVariables::FullFrameDataCSVDelimiterString = " ";  break;
		case _FullFrameTempCSVDataDelimiterIndex_Tab:		GlobalVariables::FullFrameDataCSVDelimiterString = "\t"; break;

	}

}

void RMH_ThermalViewer_SaveFullFrameTemperatureDataToCSVFile() {

	// This routine creates/saves a CSV file and formats the latest data frame into a full frame of temperature data, which is then written to the CSV file.
	// The path of the saved file is the same as the selected snapshot file path

	// Local variables - frame width and height constants
	unsigned int FrameWidth = IRCamera.FrameWidth;
	unsigned int FrameHeight = IRCamera.FrameHeight - IRCamera.FrameMetadataSize;

	// Format the data identification string of the file (FrameTempData_HHmmssddMMyyyy)
	System::String^ FileName = System::DateTime::Now.ToString("HHmmssfffddMMyyyy");
	// Format the name of the temperature frame data file
	System::String^ FrameTempDataFileNameString = "FrameTempData_" + FileName + ".txt";

	// Perform a live view single frame trigger
	RMH_ThermalViewer_TriggerLiveViewSingleFrameCapture();

	// Loop through all raw thermal data values in the associated frame data array
	for (unsigned long i = 0; i < (FrameWidth * FrameHeight); i += 4) {

		// Convert the raw thermal data to temperature data and store it in the array
		FrameTemperatureData[i + 0] = (RMH_IRThermalCamera_ReadPixelTemperature(&IRCamera, FrameThermalDataRaw[i + 0], IRCamera.ThermalCameraSupportPool) * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;
		FrameTemperatureData[i + 1] = (RMH_IRThermalCamera_ReadPixelTemperature(&IRCamera, FrameThermalDataRaw[i + 1], IRCamera.ThermalCameraSupportPool) * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;
		FrameTemperatureData[i + 2] = (RMH_IRThermalCamera_ReadPixelTemperature(&IRCamera, FrameThermalDataRaw[i + 2], IRCamera.ThermalCameraSupportPool) * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;
		FrameTemperatureData[i + 3] = (RMH_IRThermalCamera_ReadPixelTemperature(&IRCamera, FrameThermalDataRaw[i + 3], IRCamera.ThermalCameraSupportPool) * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor;

	}

	// Generate the temperature frame data CSV file and write the data to the file
	RMH_Winforms_WriteDataArrayMatrixToCSVFile(RMH_Conversion_SystemStringToStdString(GlobalVariables::SnapShotDefaultPath), RMH_Conversion_SystemStringToStdString(FrameTempDataFileNameString), &FrameTemperatureData[0], FrameWidth, FrameHeight, GlobalVariables::FullFrameDataCSVDelimiterString);

	// Write GUI status message
	RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Full Frame Temperature Data CSV, Has Been Saved To Path.", _StatusMessageType_Success);

	// Restart the live view stream
	LiveViewRunStopFlag = false;
	RMH_ThermalViewer_ToggleLiveViewStreamRunStop();

}

// ----------- Live View Stream Video Recording And Snapshot Handling Routines ------------ //

void RMH_ThermalViewer_UpdateSnapshotDefaultSaveFilePath(System::Windows::Forms::Label^ DefaultPathString) {

	// This routine updates the file location where a live view snapshot is saved

	// Read the temporary array data and sort the kernel array
	System::String^ SaveFilePathString;

	// Read the selected default save file path of the snapshot 
	SaveFilePathString = RMH_Winforms_GetSaveFileDialogDirectory();

	// Check whether a path was selected, or whether the dialog was closed
	if (SaveFilePathString == "None") {

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "No New Default Snapshot File Path Was Choosen!", _StatusMessageType_Warning);

	}
	else {

		// Update the default snapshot path
		GlobalVariables::SnapShotDefaultPath = SaveFilePathString;

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "New Default Snapshot File Path Was Choosen.", _StatusMessageType_Success);

	}

	// Update the default snapshot file path string 
	DefaultPathString->Text = "Default Save File Path:  " + GlobalVariables::SnapShotDefaultPath;

}

void RMH_ThermalViewer_UpdateVideoRecordingDefaultSaveFilePath(System::Windows::Forms::Label^ DefaultPathString) {

	// This routine updates the file location where the video recording is saved

	// Read the temporary array data and sort the kernel array
	System::String^ SaveFilePathString;

	// Read the selected default save file path of the video recording 
	SaveFilePathString = RMH_Winforms_GetSaveFileDialogDirectory();

	// Check whether a path was selected, or whether the dialog was closed
	if (SaveFilePathString == "None") {

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "No New Default Video Recording File Path Was Choosen!", _StatusMessageType_Warning);

	}
	else {

		// Update the default snapshot path
		GlobalVariables::RecordingDefaultPath = SaveFilePathString;

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "New Default Video Recording File Path Was Choosen.", _StatusMessageType_Success);

	}

	// Update the default snapshot file path string 
	DefaultPathString->Text = "Default Save File Path:  " + GlobalVariables::RecordingDefaultPath;

}

void RMH_ThermalViewer_IncludeColorBarInSnapshot() {

	// This routine handles whether the selected snapshot should include the colorbar or not

	// Toggle the include colorbar in snapshot enable flag
	IncludeColorBarSnapshotFlag = !IncludeColorBarSnapshotFlag;

	// Whether the colorbar is included in the snapshot is enabled or disabled
	if (IncludeColorBarSnapshotFlag == true) {

		// Update the button border color
		GlobalVariables::GlobalIncludeColorbarSnapButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Reset the button border color
		GlobalVariables::GlobalIncludeColorbarSnapButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	}

	// Update the button graphic
	GlobalVariables::GlobalIncludeColorbarSnapButton->Refresh();

}

void RMH_ThermalViewer_ToggleSavinfOfRawSensorDataSnapshot() {

	// This routine updates the GUI elements and control flags when a RAW sensor data snapshot 
	// has been selected to be saved together with the associated live view snapshot.

	// Toggle the save raw sensor data snapshot enable flag
	CaptureRawSensorSnapshotFlag = !CaptureRawSensorSnapshotFlag;

	// Should the raw sensor data be saved
	if (CaptureRawSensorSnapshotFlag == true) {

		// Update the button border color
		GlobalVariables::GlobalSaveRawSensorSnapButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Reset the button border color
		GlobalVariables::GlobalSaveRawSensorSnapButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	}

	// Update the button graphic
	GlobalVariables::GlobalSaveRawSensorSnapButton->Refresh();

}

void RMH_ThermalViewer_SaveLiveViewSnapshot() {

	// This routine saves a snapshot of the live view stream, with or without the colorbar and the tools panel

	// local variables
	bool SnapshotStatus = false;
	bool RawSnapshotStatus = false;

	// Check whether the live view panel is shown in the GUI - or undocked
	if (isLiveViewStreamFormOpen == true) {

		// Should the snapshot include the colorbar and the tools panel
		if (IncludeColorBarSnapshotFlag == true) {
			// Save a snapshot of the live view stream - with the colorbar and the tools panel
			SnapshotStatus = RMH_Winforms_SavePanelSnapShotPNG(GlobalVariables::GlobalStreamAndCBarPanel, GlobalVariables::SnapShotDefaultPath);
		}
		else {
			// Save a snapshot of the live view stream - without the colorbar
			SnapshotStatus = RMH_Winforms_SavePanelSnapShotPNG(GlobalVariables::GlobalLiveViewStreamPanel, GlobalVariables::SnapShotDefaultPath);
		}
	}

	// Should an associated raw sensor data snapshot be saved
	if (CaptureRawSensorSnapshotFlag == true) {

		// Save a raw sensor data snapshot from the connected thermal camera
		RawSnapshotStatus = RMH_IRThermalCamera_ConvertCapturedRawImageDataToSnapshotPNG(IRCamera.ThermalCameraSupportPool);

	}

	// Check whether the snapshot was saved correctly
	if (SnapshotStatus == true) {
		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Snapshot Has Been Saved To Path Location.", _StatusMessageType_Success);
	}
	else {
		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Could Not Save The Snapshot To Path Location!", _StatusMessageType_Error);
	}

	// Should an associated raw sensor data snapshot be saved
	if (CaptureRawSensorSnapshotFlag == true) {

		// Check whether the raw snapshot was saved correctly
		if (RawSnapshotStatus == true) {
			// Write GUI status message
			RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "RAW Snapshot Has Been Saved To Path Location.", _StatusMessageType_Success);
		}
		else {
			// Write GUI status message
			RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Could Not Save The RAW Snapshot To Path Location!", _StatusMessageType_Error);
		}

	}

}

void RMH_ThermalViewer_SaveSurfacePlotSnapshot() {

	// This routine saves a snapshot of the 3D surface plot

	// local variables
	bool SnapshotStatus = false;

	// Save a snapshot of the 3D surface plot
	SnapshotStatus = RMH_Winforms_SavePanelSnapShotPNG(GlobalVariables::GlobalSurfacePlotPanel, GlobalVariables::SnapShotDefaultPath);
	
	// Check whether the snapshot was saved correctly
	if (SnapshotStatus == true) {
		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Snapshot Has Been Saved To Path Location.", _StatusMessageType_Success);
	}
	else {
		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Could Not Save The Snapshot To Path Location!", _StatusMessageType_Error);
	}

}

void RMH_ThermalViewer_ConfigDefaultCapturingProgram(System::Object^ sender) {

	// This routine configures the default video capturing program for recording live view video

	// Cast the sender object as a WinForms Button object
	System::Windows::Forms::Button^ SettingsButton = (System::Windows::Forms::Button^)sender;

	// Read the identification tag of the settings button
	unsigned int ButtonTag = Convert::ToInt32(SettingsButton->Tag);

	// Which button has been pressed
	switch (ButtonTag) {

		// Snipping Tool
		case 0: 

			// Update the button border colors
			GlobalVariables::GlobalUseWinSnippingToolButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;
			GlobalVariables::GlobalUseWin11ScreenRecordToolButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

			// Update the default video capturing program for recording live view video
			GlobalVariables::DefaultCapturingAppPackageFamilyNameString = _MicrosoftStore_SnippingTool;


		break;

		// Screen Recorder FOr Windows 11
		case 1: 

			// Update the button border colors
			GlobalVariables::GlobalUseWinSnippingToolButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);
			GlobalVariables::GlobalUseWin11ScreenRecordToolButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

			// Update the default video capturing program for recording live view video
			GlobalVariables::DefaultCapturingAppPackageFamilyNameString = _MicrosoftStore_ScreenRecorderForWindows11;

		break;

	}

	// Update the button graphics
	GlobalVariables::GlobalUseWinSnippingToolButton->Refresh();
	GlobalVariables::GlobalUseWin11ScreenRecordToolButton->Refresh();

}

void RMH_ThermalViewer_OpenDefaultVideoCapturingApp() {

	// This routine opens the selected default video capturing application

	// Local variables
	bool AppProcessErrorStatus = false;

	// Open the selected default video capturing application
	AppProcessErrorStatus = RMH_Winforms_OpenWindowsMicrosoftStoreApp(GlobalVariables::DefaultCapturingAppPackageFamilyNameString);

	// Check whether there were any errors when opening the app
	if (AppProcessErrorStatus == true) {

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Could Not Open The Selected Capturing Program!", _StatusMessageType_Error);

	}
	else {

		// Write GUI status message
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Opening Video Capturing Program...", _StatusMessageType_Normal);

	}

}

void RMH_ThermalViewer_ToggleRecordingOfRAWDataForPostAnalysis() {

	// This routine toggles whether a RAW data recording file should be saved

	// Toggle the RAW data recording flag
	SaveRAWDataRecordingFlag = !SaveRAWDataRecordingFlag;

	// Should RAW data recording be enabled or disabled
	if (SaveRAWDataRecordingFlag == true) {

		// Update the button border color
		GlobalVariables::GlobalSaveRawAnalysisRecordingButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Reset the button border color
		GlobalVariables::GlobalSaveRawAnalysisRecordingButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	}

	// Update the button graphic
	GlobalVariables::GlobalSaveRawAnalysisRecordingButton->Refresh();

}

void RMH_ThermalViewer_StartStopVideoRecording() {

	// This routine starts the recording of video data

	// Generate and write extra RAW metadata to the frame data array 
	RMH_AnalysisMode_AddIDAndMetaDataToFrameArray(IRCamera.FrameWidth, IRCamera.FrameHeight, &IRCameraFrameData[0],
		IRCamera.ThermalCameraSupportPool, IRCamera.FrameMetadataSize, IRCamera.FrameWidthPixelOffset, IRCamera.FrameHeightPixelOffset,
		IRCamera.TemperatureCorrectionSetting, IRCamera.AmbientTemperatureSetting, IRCamera.ReflectedTemperatureSetting, IRCamera.HumiditySetting, IRCamera.EmissivitySetting, IRCamera.DistanceSetting);

	// Generate and write extra RAW metadata to the frame data array - for pool 3 cameras with NUC correction
	RMH_AnalysisMode_AddIDAndMetaDataToFrameArray(IRCamera.FrameWidth, IRCamera.FrameHeight, &FrameThermalData3Band[0],
		IRCamera.ThermalCameraSupportPool, IRCamera.FrameMetadataSize, IRCamera.FrameWidthPixelOffset, IRCamera.FrameHeightPixelOffset,
		IRCamera.TemperatureCorrectionSetting, IRCamera.AmbientTemperatureSetting, IRCamera.ReflectedTemperatureSetting, IRCamera.HumiditySetting, IRCamera.EmissivitySetting, IRCamera.DistanceSetting);

	// Check whether video recording should be started
	if (VideoRecordingStartedFlag == true && VideoFilesReadyFlag == false) {

		// Set the global frame rate variable of the recording
		RecordingFrameRateSetValue = (unsigned int)GlobalVariables::GlobalRecordingFrameRateNumericUpDown->Value;

		// Reset the video recording timeout counter variable
		RecordingFrameRateTimeOutCounter = 0;

		// Disable the use of "SaveRawAnalysisRecordingButton" when video recording starts
		GlobalVariables::GlobalSaveRawAnalysisRecordingButton->Enabled = false;

		// Check whether a RAW recording should be saved
		if (SaveRAWDataRecordingFlag == true) {

			// Configure and prepare an AVI video file for recording RAW camera data
			RMH_VideoFileRecording_SetupRecordingAnalysisModeVideoFile(GlobalVariables::RecordingDefaultPath, "RAWRecording_", IRCamera.FrameWidth, IRCamera.FrameHeight, RecordingFrameRateSetValue);

		}

		// If live view ultra resolution mode is enabled
		if (UltraResolutionEnableFlag == true) {

			// Configure and prepare an AVI video file for recording processed camera data
			RMH_VideoFileRecording_SetupLiveViewCaptureVideoFile(GlobalVariables::RecordingDefaultPath, "Recording_", IRCamera.FrameWidth * UltraResolutionScaleFactor, (IRCamera.FrameHeight - IRCamera.FrameMetadataSize) * UltraResolutionScaleFactor, RecordingFrameRateSetValue);

			// Disable the ultra resolution button in the live view tools panel
			GlobalVariables::GlobalUltraResolutionButton->Enabled = false;

		}
		else {

			// Configure and prepare an AVI video file for recording processed camera data
			RMH_VideoFileRecording_SetupLiveViewCaptureVideoFile(GlobalVariables::RecordingDefaultPath, "Recording_", IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, RecordingFrameRateSetValue);

		}

		// Update the border color of the recording tools button
		GlobalVariables::GlobalRecordingButton->FlatAppearance->BorderColor = System::Drawing::Color::Red;

		// Write status message to the GUI status text box
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Video Recording Has Started.", _StatusMessageType_Success);

		// Update the "ready" flag of the video files
		VideoFilesReadyFlag = true;

	}

	// Check whether video recording should be stopped
	if (VideoRecordingStartedFlag == false && VideoFilesReadyFlag == true) {

		// Reset the "ready" flag of the video files
		VideoFilesReadyFlag = false;

		// Check whether a RAW recording should be saved
		if (SaveRAWDataRecordingFlag == true) {

			// Close and save the recording of RAW camera data
			RMH_VideoFileRecording_CloseVideoFileWriting(_VideoFileWriteObject_RecordingAnalysisModeFile);

		}

		// Enable the ultra resolution button in the live view tools panel
		GlobalVariables::GlobalUltraResolutionButton->Enabled = true;

		// Close and save the recording of processed camera data
		RMH_VideoFileRecording_CloseVideoFileWriting(_VideoFileWriteObject_LiveViewStreamFile);

		// Reset the border color of the recording tools button
		GlobalVariables::GlobalRecordingButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

		// Write status message to the GUI status text box
		RMH_Winforms_RichTextBox_WriteLine(GlobalVariables::GlobalGUIInfoTextArea, "Video Recording Has Stopped.", _StatusMessageType_Warning);

		// Enable the use of "SaveRawAnalysisRecordingButton" when video recording starts
		GlobalVariables::GlobalSaveRawAnalysisRecordingButton->Enabled = true;

	}

	// Reset the "new recording frame" ready flag
	NewRecordFrameAvailableFlag = false;

}

// --------------------- Live View Stream Run/Stop Handling Routines --------------------- //

void RMH_ThermalViewer_ToggleLiveViewStreamRunStop() {

	// This routine toggles the live view stream run/stop state

	// Toggle the run/stop flag of the live view stream
	LiveViewRunStopFlag = !LiveViewRunStopFlag;

	// Whether the colorbar is included in the snapshot is enabled or disabled
	if (LiveViewRunStopFlag == true) {

		// Update the button border color
		GlobalVariables::GlobalLiveViewRunStopButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Reset the button border color
		GlobalVariables::GlobalLiveViewRunStopButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 255, 0, 0);

	}

	// Update the button graphic
	GlobalVariables::GlobalLiveViewRunStopButton->Refresh();

}

void RMH_ThermalViewer_TriggerLiveViewSingleFrameCapture() {

	// This routine triggers a single live view data frame capture

	// Update the run/stop flag of the live view stream
	LiveViewRunStopFlag = false;

	// Reset the button border color
	GlobalVariables::GlobalLiveViewRunStopButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 255, 255, 0);

	// Update the button graphic
	GlobalVariables::GlobalLiveViewRunStopButton->Refresh();

	// Update the live view single frame trigger flag
	LiveViewSingleFrameTriggerFlag = true;

}

// -------------- Thermal Camera Image Processing And Handling Routines -------------- //

void RMH_ThermalViewer_FrameCrabberCallback() {

	// This routine executes every time a data frame from the connected camera has been received

	// Increment the number of camera video frames read
	IRCamera.NumbOfCapturedFrames = IRCamera.NumbOfCapturedFrames + 1;
	
	// Enable thread data event - not used 
	//GlobalVariables::ThreadDataReadyEvent->Set();

}

void RMH_ThermalViewer_ImageProcessingSequence() {

	// This routine details the camera image processing of the thermal ratiometric data
	// and the implementations of various image processing techniques.
	// The routine is written to be optimized for execution in a separate CPU process thread
	// The handling of the colorbar data is likewise handled in this routine

	// Check the states of the live view run/stop and single trigger flags
	if (LiveViewRunStopFlag == true || LiveViewSingleFrameTriggerFlag == true) {

		// Is the application in "Recording Analysis" mode
		if (InRecordingAnalysisModeFlag == true) {

			// Read the selected raw video frame from the open RAW file
			RMH_VideoFileReading_ReadVideoFileFrame(CurrentPlayBackFrameValue, RecordingAnalysisModeFileInfo.NumberOfFrames, &IRCameraFrameData[0], MaximumFrameDataArraySize);

			// Every frame read is a new frame
			IsCapturedFrameNewFlag = true;

		}
		else {

			// Read raw frame data from the thermal camera
			IsCapturedFrameNewFlag = RMH_IRThermalCamera_ReadFrameRaw(&IRCameraFrameData[0], &VideoFrameSize);

		}

		// Format the raw YUY2 data to a 16-bit thermal data array - read the average value of the data
		IRCamera.Tavg_Tmp_Raw = RMH_IRThermalCamera_ConvertYUY2To14BitThermalDataArray(&IRCamera, &IRCameraFrameData[0], &FrameThermalDataRaw[0]);

		// Check whether the latest frame read is a new data frame
		if (IsCapturedFrameNewFlag == true && NewRecordFrameAvailableFlag == false) {

			// Update the "new recording frame" ready flag
			NewRecordFrameAvailableFlag = true;

		}

		// Update the live view single frame trigger flag
		LiveViewSingleFrameTriggerFlag = false;

	}

	// Read the frame metadata of the IR camera and calculate the internal IR sensor temperatures
	RMH_IRThermalCamera_ReadCalFrameMetaData(&FrameThermalDataRaw[0], &IRCamera, IRCamera.ThermalCameraSupportPool);

	// Read the maximum, minimum and center temperatures
	RMH_ThermalViewer_ReadMaxMinCentTemperatures();

	// Decide whether the hold of the values after a shutter calibration can end (the frames look normal again)
	RMH_CalibrationFreeze_ProcessFrame();

	// ---------------------------------- Generation Of The Gaussian Kernel Mask ----------------------------------- //

	// Check whether a new Gaussian kernel mask should be generated
	if (NewGaussianKernelMaskGenerateFlag == true) {

		// Reset the "a new Gaussian kernel mask should be generated" flag
		NewGaussianKernelMaskGenerateFlag = false;

		// Generate a new Gaussian kernel unsharp mask
		RMH_ImageProcessing_GenerateUnsharpKernelMask(_ImageKernelMaskFilter_Size3x3, ImageUnSharpeningSigma, &GlobalGaussian3x3KernelMask[0]);

	}

	// --------------------------------- ColorBar & Image Processing Part 1 --------------------------------- //

	// Check whether the colorbar is in automatic or manual range mode
	if (ColorBarManualRangeFlag == true && ColorBarManualHighRangeFlag == false && ColorBarManualLowRangeFlag == false) {

		// Set the maximum and minimum temperature range values of the colorbar
		GlobalVariables::OpenGLColorBar->RMH_OpenGL_SetColorBarMaxMinRangeTemperature(ColorBarInitialManualRangeMaxTemp, ColorBarInitialManualRangeMinTemp);

		// Read the maximum and minimum range values of the colorbar in manual range mode
		ManualTempRangeSetValues = GlobalVariables::OpenGLColorBar->RMH_OpenGL_ReadColorBarRangeMaxMinValues();

		// Is image sharpening enabled
		if (LiveViewImageSharpeningEnableFlag == true) {

			// Implements linear automatic gain control for the image data - convert to grayscale - manual range
			RMH_IRThermalCamera_LinearAutomaticGainControlTemp(&FrameThermalDataRaw[0], &AGCSharpFrameDataArray[0], IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, _ImageProcessing_ImageResolution_14Bit, 0,
				ManualTempRangeSetValues.ManualMaxRangeTemp, ManualTempRangeSetValues.ManualMinRangeTemp, TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor);

			// Perform image sharpening with Gaussian unsharp masking
			RMH_ImageProcessing_2DUnsharpMaskKernelImageSharpening(&AGCSharpFrameDataArray[0], _ImageProcessing_ImageResolution_14Bit, IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, _ImageKernelMaskFilter_Size3x3, &GlobalGaussian3x3KernelMask[0], ImageSharpeningStrength, ShowUnsharpenMaskImageFlag, &AGCFrameDataArray[0]);

		}
		else {

			// Implements linear automatic gain control for the image data - convert to grayscale - manual range
			RMH_IRThermalCamera_LinearAutomaticGainControlTemp(&FrameThermalDataRaw[0], &AGCFrameDataArray[0], IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, _ImageProcessing_ImageResolution_14Bit, 0,
				ManualTempRangeSetValues.ManualMaxRangeTemp, ManualTempRangeSetValues.ManualMinRangeTemp, TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor);

		}

	}
	else if (ColorBarManualRangeFlag == false && ColorBarManualHighRangeFlag == true && ColorBarManualLowRangeFlag == false) {

		// Set the maximum and minimum temperature range values of the colorbar
		GlobalVariables::OpenGLColorBar->RMH_OpenGL_SetColorBarMaxMinRangeTemperature(ColorBarInitialManualRangeMaxTemp, MinimumTemperature);

		// Read the maximum and minimum range values of the colorbar in manual range mode
		ManualTempRangeSetValues = GlobalVariables::OpenGLColorBar->RMH_OpenGL_ReadColorBarRangeMaxMinValues();

		// Is image sharpening enabled
		if (LiveViewImageSharpeningEnableFlag == true) {

			// Implements linear automatic gain control for the image data - convert to grayscale - manual range
			RMH_IRThermalCamera_LinearAutomaticGainControlTemp(&FrameThermalDataRaw[0], &AGCSharpFrameDataArray[0], IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, _ImageProcessing_ImageResolution_14Bit, 0,
				ManualTempRangeSetValues.ManualMaxRangeTemp, MinimumTemperature, TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor);

			// Perform image sharpening with Gaussian unsharp masking
			RMH_ImageProcessing_2DUnsharpMaskKernelImageSharpening(&AGCSharpFrameDataArray[0], _ImageProcessing_ImageResolution_14Bit, IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, _ImageKernelMaskFilter_Size3x3, &GlobalGaussian3x3KernelMask[0], ImageSharpeningStrength, ShowUnsharpenMaskImageFlag, &AGCFrameDataArray[0]);

		}
		else {

			// Implements linear automatic gain control for the image data - convert to grayscale - manual range
			RMH_IRThermalCamera_LinearAutomaticGainControlTemp(&FrameThermalDataRaw[0], &AGCFrameDataArray[0], IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, _ImageProcessing_ImageResolution_14Bit, 0,
				ManualTempRangeSetValues.ManualMaxRangeTemp, MinimumTemperature, TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor);

		}

	}
	else if (ColorBarManualRangeFlag == false && ColorBarManualHighRangeFlag == false && ColorBarManualLowRangeFlag == true) {

		// Set the maximum and minimum temperature range values of the colorbar
		GlobalVariables::OpenGLColorBar->RMH_OpenGL_SetColorBarMaxMinRangeTemperature(MaximumTemperature, ColorBarInitialManualRangeMinTemp);

		// Read the maximum and minimum range values of the colorbar in manual range mode
		ManualTempRangeSetValues = GlobalVariables::OpenGLColorBar->RMH_OpenGL_ReadColorBarRangeMaxMinValues();

		// Is image sharpening enabled
		if (LiveViewImageSharpeningEnableFlag == true) {

			// Implements linear automatic gain control for the image data - convert to grayscale - manual range
			RMH_IRThermalCamera_LinearAutomaticGainControlTemp(&FrameThermalDataRaw[0], &AGCSharpFrameDataArray[0], IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, _ImageProcessing_ImageResolution_14Bit, 0,
				MaximumTemperature, ManualTempRangeSetValues.ManualMinRangeTemp, TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor);

			// Perform image sharpening with Gaussian unsharp masking
			RMH_ImageProcessing_2DUnsharpMaskKernelImageSharpening(&AGCSharpFrameDataArray[0], _ImageProcessing_ImageResolution_14Bit, IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, _ImageKernelMaskFilter_Size3x3, &GlobalGaussian3x3KernelMask[0], ImageSharpeningStrength, ShowUnsharpenMaskImageFlag, &AGCFrameDataArray[0]);

		}
		else {

			// Implements linear automatic gain control for the image data - convert to grayscale - manual range
			RMH_IRThermalCamera_LinearAutomaticGainControlTemp(&FrameThermalDataRaw[0], &AGCFrameDataArray[0], IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, _ImageProcessing_ImageResolution_14Bit, 0,
				MaximumTemperature, ManualTempRangeSetValues.ManualMinRangeTemp, TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor);

		}

	}
	else {

		// Set the maximum and minimum temperature range values of the colorbar
		GlobalVariables::OpenGLColorBar->RMH_OpenGL_SetColorBarMaxMinRangeTemperature(MaximumTemperature, MinimumTemperature);

		// Is image sharpening enabled
		if (LiveViewImageSharpeningEnableFlag == true) {

			// Implements linear automatic gain control for the image data - convert to grayscale - adaptive range
			RMH_ImageProcessing_LinearAutomaticGainControlRaw(&FrameThermalDataRaw[0], &AGCSharpFrameDataArray[0], IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, _ImageProcessing_ImageResolution_14Bit, 0, IRCamera.Tmax_Tmp_Raw, IRCamera.Tmin_Tmp_Raw);

			// Perform image sharpening with Gaussian unsharp masking
			RMH_ImageProcessing_2DUnsharpMaskKernelImageSharpening(&AGCSharpFrameDataArray[0], _ImageProcessing_ImageResolution_14Bit, IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, _ImageKernelMaskFilter_Size3x3, &GlobalGaussian3x3KernelMask[0], ImageSharpeningStrength, ShowUnsharpenMaskImageFlag, &AGCFrameDataArray[0]);

		}
		else {

			// Implements linear automatic gain control for the image data - convert to grayscale - adaptive range
			RMH_ImageProcessing_LinearAutomaticGainControlRaw(&FrameThermalDataRaw[0], &AGCFrameDataArray[0], IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, _ImageProcessing_ImageResolution_14Bit, 0, IRCamera.Tmax_Tmp_Raw, IRCamera.Tmin_Tmp_Raw);

		}

	}

	// Format the major and minor tick label strings of the colorbar
	GlobalVariables::OpenGLColorBar->RMH_OpenGL_FormatColorBarTickAndTagLabelStrings(GlobalVariables::DefaultTempUnitString);

	// Update the position of the maximum, minimum and center temperature indicator arrows of the colorbar
	GlobalVariables::OpenGLColorBar->RMH_OpenGL_UpdateColorBarMaxMinCenterTempArrowsPos(MaximumTemperature, MinimumTemperature, CenterTemperature);

	// ------------------------------ Color Palette & Image Processing Part 2 ------------------------------- //

	// Read the positions of the colorbar maximum and minimum tags
	ColorBarMaxMinTagPositions = GlobalVariables::OpenGLColorBar->RMH_OpenGL_ReadColorBarTagsPositions();

	// Should the live view color palette range be scaled in the colorbar
	if (LiveViewPaletteRangeScalingEnableFlag == true) {

		// Update the maximum and minimum range positions of the live view color palette
		LiveViewPaletteTagPositions = ColorBarMaxMinTagPositions;

	}

	// Compensate for the inverted live view color palette
	if (InvertLiveViewPaletteFlag == true) {

		// Format the live view color palette within the configured colorbar maximum and minimum tag temperature range
		RMH_ImageProcessing_FormatColorPaletteRangeInsideBackgroundPalette(ColorPalettePtr, InvertLiveViewPaletteFlag, AdaptFullColorBarPaletteRangeFlag, ColorBarBackPalettePtr, InvertColorBarBackgroundPaletteFlag,
			LiveViewPaletteTagPositions.MinimumTagPos - 1, LiveViewPaletteTagPositions.MaximumTagPos, FormattedLiveViewPalette);

	}
	else {

		// Format the live view color palette within the configured colorbar maximum and minimum tag temperature range
		RMH_ImageProcessing_FormatColorPaletteRangeInsideBackgroundPalette(ColorPalettePtr, InvertLiveViewPaletteFlag, AdaptFullColorBarPaletteRangeFlag, ColorBarBackPalettePtr, InvertColorBarBackgroundPaletteFlag,
			_ImageProcessing_ImageResolution_14Bit - LiveViewPaletteTagPositions.MaximumTagPos, _ImageProcessing_ImageResolution_14Bit - (LiveViewPaletteTagPositions.MinimumTagPos - 1), FormattedLiveViewPalette);

	}

	// Write the formatted live view color palette to the colorbar data structure 
	GlobalVariables::OpenGLColorBar->RMH_OpenGL_LoadFirstColorPalettesData(FormattedLiveViewPalette);
	
	// Is the dual color palette enabled
	if (DualColorPaletteEnableFlag == true) {

		// Should the dual live view color palette range be scaled in the colorbar
		if (DualPaletteRangeScalingEnableFlag == true) {

			// Update the maximum and minimum range positions of the dual color palette
			DualLiveViewPaletteTagPositions = ColorBarMaxMinTagPositions;

		}

		// Compensate for the inverted dual live view color palette
		if (InvertLiveViewDualPaletteFlag == true) {

			// Format the live view color palette within the configured colorbar maximum and minimum tag temperature range
			RMH_ImageProcessing_FormatColorPaletteRangeInsideBackgroundPalette(DualColorPalettePtr, InvertLiveViewDualPaletteFlag, AdaptFullColorBarPaletteRangeFlag, ColorBarBackPalettePtr, InvertColorBarBackgroundPaletteFlag,
				DualLiveViewPaletteTagPositions.MinimumTagPos - 1, DualLiveViewPaletteTagPositions.MaximumTagPos, FormattedDualLiveViewPalette);

		}
		else {

			// Format the live view color palette within the configured colorbar maximum and minimum tag temperature range
			RMH_ImageProcessing_FormatColorPaletteRangeInsideBackgroundPalette(DualColorPalettePtr, InvertLiveViewDualPaletteFlag, AdaptFullColorBarPaletteRangeFlag, ColorBarBackPalettePtr, InvertColorBarBackgroundPaletteFlag,
				_ImageProcessing_ImageResolution_14Bit - DualLiveViewPaletteTagPositions.MaximumTagPos, _ImageProcessing_ImageResolution_14Bit - (DualLiveViewPaletteTagPositions.MinimumTagPos - 1), FormattedDualLiveViewPalette);

		}

		// Write the formatted dual live view color palette to the colorbar data structure 
		GlobalVariables::OpenGLColorBar->RMH_OpenGL_LoadSecondColorPalettesData(FormattedDualLiveViewPalette);

		// Map the frame data to the selected color palette format - with dual color palette
		RMH_ImageProcessing_ApplyOverlayedPaletteToGrayScaleImageData(
			&AGCFrameDataArray[0], &ProcessedThermalImage[0],
			IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize,
			FormattedLiveViewPalette, FormattedDualLiveViewPalette,
			InvertLiveViewPaletteFlag, InvertLiveViewDualPaletteFlag,
			DualPaletteRectPosition.RectangleX0Pos, DualPaletteRectPosition.RectangleY0Pos,
			DualPaletteRectPosition.RectangleWidth, DualPaletteRectPosition.RectangleHeight);

	}
	else {

		// Map the frame data to the selected color palette format
		RMH_ImageProcessing_ApplyColorPaletteToGrayscaleImageData(&AGCFrameDataArray[0], IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, FormattedLiveViewPalette, InvertLiveViewPaletteFlag, &ProcessedThermalImage[0]);

	}

	// ----------------------------------------------- Histogram ------------------------------------------------ //

	// Is the live view histogram panel enabled
	if (LiveViewHistogramEnableFlag == true && LiveViewHistogramDataReadyFlag == false) {

		// Which palette should the histogram be rendered with
		if (HistogramDualOrLiveViewPaletteFlag == false) {

			// Should the formatted or the full color palette be shown 
			if (HistogramShowRangedPaletteFlag == true) {

				// Load histogram color palette
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_LoadHistogramColorPalette(FormattedLiveViewPalette);

			}
			else {

				// Load histogram color palette
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_LoadHistogramColorPalette(ColorPalettePtr);

			}

		}
		else {

			// Should the formatted or the full color palette be shown 
			if (HistogramShowRangedPaletteFlag == true) {

				// Load histogram color palette
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_LoadHistogramColorPalette(FormattedDualLiveViewPalette);

			}
			else {

				// Load histogram color palette
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_LoadHistogramColorPalette(DualColorPalettePtr);

			}

		}

		// Check whether the colorbar is in automatic or manual range mode
		if (ColorBarManualRangeFlag == true && ColorBarManualHighRangeFlag == false && ColorBarManualLowRangeFlag == false) {

			// Is the data source of the histogram the live view data
			if (HistogramDataSourceTag == 5) {

				// Format and distribute the frame data into histogram bins - manual range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataTemp(&IRCamera, &FrameThermalDataRaw[0],
					IRCamera.FrameWidth * (IRCamera.FrameHeight - IRCamera.FrameMetadataSize), 
					ManualTempRangeSetValues.ManualMaxRangeTemp, ManualTempRangeSetValues.ManualMinRangeTemp,
					TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, IRCamera.ThermalCameraSupportPool);

			}
			// Is the data source of the histogram the live view zoom data
			else if (HistogramDataSourceTag == 6) {

				// Format and distribute the selected zoom ROI data into histogram bins - manual range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataTemp(&IRCamera, &ZoomROIxAreaRawPixelValues[0],
					ZoomROIAreaPixelValues.ROIAreaNmbOfPixels, ManualTempRangeSetValues.ManualMaxRangeTemp, ManualTempRangeSetValues.ManualMinRangeTemp,
					TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, IRCamera.ThermalCameraSupportPool);

			}
			else if (HistogramDataSourceTag >= _MaxNumberOfMovableRectangles - _NumberOfNonMainLiveViewROIs) {

				// Format and distribute the selected ROI data into histogram bins - manual range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataTemp(&IRCamera, &ROIxAreaRawPixelValues[0],
					ROIAreaPixelValues[HistogramDataSourceTag - (_MaxNumberOfMovableRectangles - _NumberOfNonMainLiveViewROIs)].ROIAreaNmbOfPixels,
					ManualTempRangeSetValues.ManualMaxRangeTemp, ManualTempRangeSetValues.ManualMinRangeTemp,
					TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, IRCamera.ThermalCameraSupportPool);

			}
			else {

				// Format and distribute the selected line data into histogram bins - manual range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataLine(&IRCamera, &FrameThermalDataRaw[0],
					&TempLinesPositions[HistogramDataSourceTag].LineXCordinates[0],
					&TempLinesPositions[HistogramDataSourceTag].LineYCordinates[0],
					TempLinesPositions[HistogramDataSourceTag].LinePixelLength,
					ManualTempRangeSetValues.ManualMaxRangeTemp,
					ManualTempRangeSetValues.ManualMinRangeTemp, 
					TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor);

			}

		}
		else if (ColorBarManualRangeFlag == false && ColorBarManualHighRangeFlag == true && ColorBarManualLowRangeFlag == false) {

			// Is the data source of the histogram the live view data
			if (HistogramDataSourceTag == 5) {

				// Format and distribute the frame data into histogram bins - manual range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataTemp(&IRCamera, &FrameThermalDataRaw[0],
					IRCamera.FrameWidth * (IRCamera.FrameHeight - IRCamera.FrameMetadataSize),
					ManualTempRangeSetValues.ManualMaxRangeTemp, MinimumTemperature,
					TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, IRCamera.ThermalCameraSupportPool);

			}
			// Is the data source of the histogram the live view zoom data
			else if (HistogramDataSourceTag == 6) {

				// Format and distribute the selected zoom ROI data into histogram bins - manual range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataTemp(&IRCamera, &ZoomROIxAreaRawPixelValues[0],
					ZoomROIAreaPixelValues.ROIAreaNmbOfPixels, ManualTempRangeSetValues.ManualMaxRangeTemp, MinimumTemperature,
					TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, IRCamera.ThermalCameraSupportPool);

			}
			else if (HistogramDataSourceTag >= _MaxNumberOfMovableRectangles - _NumberOfNonMainLiveViewROIs) {

				// Format and distribute the selected ROI data into histogram bins - manual range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataTemp(&IRCamera, &ROIxAreaRawPixelValues[0],
					ROIAreaPixelValues[HistogramDataSourceTag - (_MaxNumberOfMovableRectangles - _NumberOfNonMainLiveViewROIs)].ROIAreaNmbOfPixels,
					ManualTempRangeSetValues.ManualMaxRangeTemp, MinimumTemperature,
					TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, IRCamera.ThermalCameraSupportPool);

			}
			else {

				// Format and distribute the selected line data into histogram bins - manual range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataLine(&IRCamera, &FrameThermalDataRaw[0],
					&TempLinesPositions[HistogramDataSourceTag].LineXCordinates[0],
					&TempLinesPositions[HistogramDataSourceTag].LineYCordinates[0],
					TempLinesPositions[HistogramDataSourceTag].LinePixelLength,
					ManualTempRangeSetValues.ManualMaxRangeTemp,
					MinimumTemperature,
					TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor);

			}

		}
		else if (ColorBarManualRangeFlag == false && ColorBarManualHighRangeFlag == false && ColorBarManualLowRangeFlag == true) {

			// Is the data source of the histogram the live view data
			if (HistogramDataSourceTag == 5) {

				// Format and distribute the frame data into histogram bins - manual range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataTemp(&IRCamera, &FrameThermalDataRaw[0],
					IRCamera.FrameWidth * (IRCamera.FrameHeight - IRCamera.FrameMetadataSize),
					MaximumTemperature, ManualTempRangeSetValues.ManualMinRangeTemp,
					TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, IRCamera.ThermalCameraSupportPool);

			}
			// Is the data source of the histogram the live view zoom data
			else if (HistogramDataSourceTag == 6) {

				// Format and distribute the selected zoom ROI data into histogram bins - manual range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataTemp(&IRCamera, &ZoomROIxAreaRawPixelValues[0],
					ZoomROIAreaPixelValues.ROIAreaNmbOfPixels, MaximumTemperature, ManualTempRangeSetValues.ManualMinRangeTemp,
					TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, IRCamera.ThermalCameraSupportPool);

			}
			else if (HistogramDataSourceTag >= _MaxNumberOfMovableRectangles - _NumberOfNonMainLiveViewROIs) {

				// Format and distribute the selected ROI data into histogram bins - manual range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataTemp(&IRCamera, &ROIxAreaRawPixelValues[0],
					ROIAreaPixelValues[HistogramDataSourceTag - (_MaxNumberOfMovableRectangles - _NumberOfNonMainLiveViewROIs)].ROIAreaNmbOfPixels,
					MaximumTemperature, ManualTempRangeSetValues.ManualMinRangeTemp,
					TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor, IRCamera.ThermalCameraSupportPool);

			}
			else {

				// Format and distribute the selected line data into histogram bins - manual range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataLine(&IRCamera, &FrameThermalDataRaw[0],
					&TempLinesPositions[HistogramDataSourceTag].LineXCordinates[0],
					&TempLinesPositions[HistogramDataSourceTag].LineYCordinates[0],
					TempLinesPositions[HistogramDataSourceTag].LinePixelLength,
					MaximumTemperature,
					ManualTempRangeSetValues.ManualMinRangeTemp,
					TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor);

			}

		}
		else {

			// Is the data source of the histogram the live view data
			if (HistogramDataSourceTag == 5) {

				// Format and distribute the frame data into histogram bins - auto range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataRaw(&FrameThermalDataRaw[0],
					IRCamera.FrameWidth * (IRCamera.FrameHeight - IRCamera.FrameMetadataSize), IRCamera.Tmax_Tmp_Raw, IRCamera.Tmin_Tmp_Raw);

			}
			// Is the data source of the histogram the live view zoom data
			else if (HistogramDataSourceTag == 6) {

				// Format and distribute the selected zoom ROI data into histogram bins - auto range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataRaw(&ZoomROIxAreaRawPixelValues[0],
					ZoomROIAreaPixelValues.ROIAreaNmbOfPixels, IRCamera.Tmax_Tmp_Raw, IRCamera.Tmin_Tmp_Raw);

			}
			else if (HistogramDataSourceTag >= _MaxNumberOfMovableRectangles - _NumberOfNonMainLiveViewROIs) {

				// Format and distribute the selected ROI data into histogram bins - auto range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataRaw(&ROIxAreaRawPixelValues[0],
					ROIAreaPixelValues[HistogramDataSourceTag - (_MaxNumberOfMovableRectangles - _NumberOfNonMainLiveViewROIs)].ROIAreaNmbOfPixels,
					IRCamera.Tmax_Tmp_Raw, IRCamera.Tmin_Tmp_Raw);

			}
			else {

				// Format and distribute the selected line data into histogram bins - auto range
				GlobalVariables::OpenGLHistogram->RMH_OpenGL_FormatHistogramBinDataLine(&IRCamera, &FrameThermalDataRaw[0],
					&TempLinesPositions[HistogramDataSourceTag].LineXCordinates[0],
					&TempLinesPositions[HistogramDataSourceTag].LineYCordinates[0],
					TempLinesPositions[HistogramDataSourceTag].LinePixelLength,
					(RMH_IRThermalCamera_ReadPixelTemperature(&IRCamera, IRCamera.Tmax_Tmp_Raw, IRCamera.ThermalCameraSupportPool) * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor,
					(RMH_IRThermalCamera_ReadPixelTemperature(&IRCamera, IRCamera.Tmin_Tmp_Raw, IRCamera.ThermalCameraSupportPool) * TemperatureUnitScaleFactor) + TemperatureUnitOffsetFactor,
					TemperatureUnitScaleFactor, TemperatureUnitOffsetFactor);

			}

		}

		// Update the "Histogram data is ready for rendering" flag
		LiveViewHistogramDataReadyFlag = true;

	}

	// ------------------------------------------ Temperature Tracking ------------------------------------------- //

	// Read the active ROI max/min temperatures and format the associated label strings for rendering
	RMH_ThermalViewer_ReadAndFormatROITempAndLabels();

	// Read the temperatures of the active temperature measurements and format the associated label strings for rendering 
	RMH_ThermalViewer_ReadAndFormatTempMeasurementsAndLabels();

	// Read the temperatures of the active temperature lines and format the associated label strings for rendering 
	RMH_ThermalViewer_ReadAndFormatLinesMaxMinAvgTempsAndLabels();

	// Is maximum temperature tracking enabled
	if (MaxTempTrackingEnableFlag == true) {

		// Format the max temperature label for rendering on the live view
		RMH_ThermalViewer_FormatMaximumTemperatureLabel();

	}

	// Is minimum temperature tracking enabled
	if (MinTempTrackingEnableFlag == true) {

		// Format the min temperature label for rendering on the live view
		RMH_ThermalViewer_FormatMinimumTemperatureLabel();

	}

	// Is center temperature tracking enabled
	if (CenterTempTrackingEnableFlag == true) {

		// Format the center temperature label for rendering on the live view
		RMH_ThermalViewer_FormatCenterTemperatureLabel();

	}

	// If mouse cursor temperature tracking is enabled
	if (CursorTempTrackEnableFlag == true) {

		// Read and format the temperature and label for the mouse cursor label rendering on the live view
		RMH_ThermalViewer_ReadAndFormatMouseCursorTempAndLabel();

	}

	// ---------------------------------------------- 2D Plot Data ---------------------------------------------- //

	// Last good 2D plot values - held while the camera is calibrating
	static double Plot2DLastGoodValues[10] = { std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(),
		std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN() };

	// Is the temperature plot form visible
	if (isTempMeasurementsFormDocked == true || isTempMeasurementsFormUndocked == true) {

		// Add measurements to the active 2D plot data sets 
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_AddDataPointToPlotDataSet(RMH_FreezeValueDuringCalibration(Plot2DDataSet1SourcePointer, &Plot2DLastGoodValues[0]), _2DPlotDataSet_1);
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_AddDataPointToPlotDataSet(RMH_FreezeValueDuringCalibration(Plot2DDataSet2SourcePointer, &Plot2DLastGoodValues[1]), _2DPlotDataSet_2);
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_AddDataPointToPlotDataSet(RMH_FreezeValueDuringCalibration(Plot2DDataSet3SourcePointer, &Plot2DLastGoodValues[2]), _2DPlotDataSet_3);
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_AddDataPointToPlotDataSet(RMH_FreezeValueDuringCalibration(Plot2DDataSet4SourcePointer, &Plot2DLastGoodValues[3]), _2DPlotDataSet_4);
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_AddDataPointToPlotDataSet(RMH_FreezeValueDuringCalibration(Plot2DDataSet5SourcePointer, &Plot2DLastGoodValues[4]), _2DPlotDataSet_5);
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_AddDataPointToPlotDataSet(RMH_FreezeValueDuringCalibration(Plot2DDataSet6SourcePointer, &Plot2DLastGoodValues[5]), _2DPlotDataSet_6);
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_AddDataPointToPlotDataSet(RMH_FreezeValueDuringCalibration(Plot2DDataSet7SourcePointer, &Plot2DLastGoodValues[6]), _2DPlotDataSet_7);
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_AddDataPointToPlotDataSet(RMH_FreezeValueDuringCalibration(Plot2DDataSet8SourcePointer, &Plot2DLastGoodValues[7]), _2DPlotDataSet_8);
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_AddDataPointToPlotDataSet(RMH_FreezeValueDuringCalibration(Plot2DDataSet9SourcePointer, &Plot2DLastGoodValues[8]), _2DPlotDataSet_9);
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_AddDataPointToPlotDataSet(RMH_FreezeValueDuringCalibration(Plot2DDataSet10SourcePointer, &Plot2DLastGoodValues[9]), _2DPlotDataSet_10);

		// Scroll the event markers of the plot one sample to the left, together with the data
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_AdvancePlotMarkers();

		// Read the maximum and minimum values of all active data sets and set the Y-axis range variables of the plot
		GlobalVariables::OpenGL2DPlot->RMH_OpenGL_ReadDataSetsMaxMinDataRangeValues();

	}

	// ------------------------------------------- Temperature Alarms ------------------------------------------- //

	// Monitor the active temperature alarms and update their statuses
	RMH_ThermalViewer_MonitorEnabledTempAlarmsStatus();

	// ---------------------------------------- Live View Statistics Data ---------------------------------------- //

	// Calculate the data of the live view statistics window
	RMH_ThermalViewer_CalLiveViewStatisticsData();

	// ---------------------------------------------------------------------------------------------------------- //

}

void RMH_ThermalViewer_SecondaryProcessingSequence() {

	// This routine is used as a secondary processing thread

	// Local variables
	unsigned int FrameWidth = IRCamera.FrameWidth; 
	unsigned int FrameHeight = IRCamera.FrameHeight - IRCamera.FrameMetadataSize;

	// If live view ultra resolution mode is enabled
	if (UltraResolutionEnableFlag == true && UltraResolutionImageDataReadyFlag == false && UltraResolutionImageDataReadyZoomFlag == false) {

		// Perform bilinear 2D interpolation of the AGC image data
		RMH_ImageProcessing_2DBilinearInterpolation(&AGCFrameDataArray[0], FrameWidth, FrameHeight, FrameWidth * UltraResolutionScaleFactor, FrameHeight * UltraResolutionScaleFactor, &UltraResolutionImage[0]);

		// Is the dual color palette enabled
		if (DualColorPaletteEnableFlag == true) {

			// Map the frame data to the selected color palette format - with dual color palette
			RMH_ImageProcessing_ApplyOverlayedPaletteToGrayScaleImageData(
				&UltraResolutionImage[0], &PrecessedUltraResolutionImage[0],
				FrameWidth * UltraResolutionScaleFactor, FrameHeight * UltraResolutionScaleFactor,
				FormattedLiveViewPalette, FormattedDualLiveViewPalette,
				InvertLiveViewPaletteFlag, InvertLiveViewDualPaletteFlag,
				DualPaletteRectPosition.RectangleX0Pos * UltraResolutionScaleFactor, DualPaletteRectPosition.RectangleY0Pos * UltraResolutionScaleFactor,
				DualPaletteRectPosition.RectangleWidth * UltraResolutionScaleFactor, DualPaletteRectPosition.RectangleHeight * UltraResolutionScaleFactor);

		}
		else {

			// Map the frame data to the selected color palette format
			RMH_ImageProcessing_ApplyColorPaletteToGrayscaleImageData(&UltraResolutionImage[0], FrameWidth * UltraResolutionScaleFactor, FrameHeight * UltraResolutionScaleFactor, FormattedLiveViewPalette, InvertLiveViewPaletteFlag, &PrecessedUltraResolutionImage[0]);

		}

		// Update the "ultra resolution image" finished processing and ready flag
		UltraResolutionImageDataReadyFlag = true;
		UltraResolutionImageDataReadyZoomFlag = true;

	}

}

void RMH_ThermalViewer_ToggleEnhancedLiveViewResolution() {

	// This routine enables or disables the live view enhanced image resolution mode

	// Handle the new state of the enable flag
	if (EnhancedResEnableFlag == true) {

		// Update the button border color
		GlobalVariables::GlobalEnhancedResButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Reset the button border color
		GlobalVariables::GlobalEnhancedResButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	}

	// Enable or disable enhanced image resolution mode
	GlobalVariables::OpenGLRender->RMH_OpenGL_EnableTextureLinearInterpolation(EnhancedResEnableFlag);

}

void RMH_ThermalViewer_ToggleLiveViewImageSharpening() {

	// This routine enables or disables the live view image sharpening feature

	// Toggle the live view image sharpening enable flag
	LiveViewImageSharpeningEnableFlag = !LiveViewImageSharpeningEnableFlag;

	// Handle the new state of the enable flag
	if (LiveViewImageSharpeningEnableFlag == true) {

		// Update the button border color
		GlobalVariables::GlobalImageSharpButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Reset the button border color
		GlobalVariables::GlobalImageSharpButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	}

}

void RMH_ThermalViewer_ToggleLiveViewUltraResolution() {

	// This routine enables or disables the live view ultra image resolution mode

	// Handle the state of the enable flag
	if (UltraResolutionEnableFlag == true) {

		// Update the button border color
		GlobalVariables::GlobalUltraResolutionButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Reset the button border color
		GlobalVariables::GlobalUltraResolutionButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	}

	// Enable or disable ultra resolution mode
	GlobalVariables::OpenGLRender->RMH_LiveViewStream_UltraResolutionMode(UltraResolutionEnableFlag);

}

// --------------- Live View Aspect Ratio Button And Event Handling Routines ---------------- //

void RMH_ThermalViewer_UpdateAspectRatioButtonBorderColor() {

	// This routine sets the start state of the live view aspect ratio button

	// Check the current aspect ratio setting
	if (FixedLiveViewAspectRatio == true) {

		// Update the aspect ratio button border color
		GlobalVariables::GlobalFixedAspectRatioButton->FlatAppearance->BorderColor = System::Drawing::Color::Lime;

	}
	else {

		// Update the aspect ratio button border color
		GlobalVariables::GlobalFixedAspectRatioButton->FlatAppearance->BorderColor = System::Drawing::Color::FromArgb(255, 40, 40, 40);

	}

}

// -------------------- Surface Plot Update And Handling Routines -------------------- //

void RMH_ThermalViewer_UpdateSurfacePlotMenuScreen(unsigned int SurfacePlotPanelWidth, unsigned int SurfacePlotPanelHeight) {

	// This routine updates the surface plot with the latest processed data

	// Render 3. dimensional Surface Plot
	GlobalVariables::OpenGLSurfacePlot->RMH_OpenGL_RenderSurfacePlot(SurfacePlotPanelWidth, SurfacePlotPanelHeight, &ProcessedThermalImage[0], IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, &FrameThermalDataRaw[0], IRCamera.Tmax_Tmp_Raw, IRCamera.Tmin_Tmp_Raw);

}

// ----------------------- 2D Plot Update And Handling Routines ---------------------- //

void RMH_ThermalViewer_Update2DPlotMenuScreen(unsigned int PlotPanelWidth, unsigned int PlotPanelHeight) {

	// This routine updates the 2D plot with the latest processed data

	// Render 2. dimensional X/Y Plot
	GlobalVariables::OpenGL2DPlot->RMH_OpenGL_Render2DPlot(PlotPanelWidth, PlotPanelHeight, GlobalVariables::DefaultTempUnitString);

}

// ----------------- Temperature Alarm Update And Handling Routines ----------------- //

void RMH_ThermalViewer_UpdateTemperatureAlarmsSubMenuStatusLabels() {

	// This routine updates the status labels of the relevant temperature alarms 

	// Update the status labels of the active temperature alarms
	RMH_ThermalViewer_UpdateTempAlarmsStatusLabels();

}

// --------------- Live View Update, Recording And Handling Routines ---------------- //

void RMH_ThermalViewer_WriteDataToVideoRecordingFilesSequence() {

	// This routine handles writing the relevant data to video files, if video recording has started

	// Check whether a new video data frame is ready
	if (NewRecordFrameAvailableFlag == true) {

		// Increment the video recording timeout counter variable
		RecordingFrameRateTimeOutCounter = RecordingFrameRateTimeOutCounter + 1;

		// Check whether the video recording timeout counter variable has reached the set point value
		if (RecordingFrameRateTimeOutCounter >= (IRCamera.FrameRate / RecordingFrameRateSetValue)) {

			// Handle writing the selected camera pool data to video files, if video recording has started and is ready
			RMH_IRThermalCamera_WriteDataToVideoRecordingFilesSequence(IRCamera.ThermalCameraSupportPool);

			// Reset the video recording timeout counter variable
			RecordingFrameRateTimeOutCounter = 0;

		}

		// Reset the "new recording frame" ready flag
		NewRecordFrameAvailableFlag = false;

	}

}

// ZOOM TEMPERATURE LABELS - NOT FINISHED !!!
void RMH_ThermalViewer_UpdateLiveView(unsigned int LiveViewPanelWidth, unsigned int LiveViewPanelHeight, bool FixedAspectRatio, unsigned int ColorBarPanelWidth, unsigned int ColorBarPanelHeight, unsigned int HistogramPanelWidth, unsigned int HistogramPanelHeight) {

	// This routine updates the live view video stream, the colorbar and the live view histogram with the latest processed image data

	// Read the temporary array data and sort the kernel array
	unsigned int i = 0;

	// Render the colorbar with the associated tick lines, labels and additional graphical objects
	GlobalVariables::OpenGLColorBar->RMH_OpenGL_RenderColorBar(ColorBarPanelWidth, ColorBarPanelHeight, DualColorPaletteEnableFlag, NmbOfColorBarTempTicks, ColorBarCenterTrackEnableFlag, ColorBarManualRangeFlag, ColorBarManualHighRangeFlag, ColorBarManualLowRangeFlag);

	// If live view ultra resolution mode is enabled
	if (UltraResolutionEnableFlag == true) {

		// Is the ultra resolution image data finished processing and ready
		if (UltraResolutionImageDataReadyFlag == true) {

			// Render the latest processed ultra resolution image data in the live view texture panel 
			GlobalVariables::OpenGLRender->RMH_OpenGL_RenderGrayscaleUltraResolutionImageData(LiveViewPanelWidth, LiveViewPanelHeight,
				PrecessedUltraResolutionImage, IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize,
				IRCamera.FrameWidth * UltraResolutionScaleFactor, (IRCamera.FrameHeight - IRCamera.FrameMetadataSize) * UltraResolutionScaleFactor, FixedAspectRatio);

			// Reset the "ultra resolution image" finished processing and ready flag
			UltraResolutionImageDataReadyFlag = false;

		}

	}
	else {

		// Render the latest processed image data in the live view texture panel 
		GlobalVariables::OpenGLRender->RMH_OpenGL_RenderGrayscale16BitImageData(LiveViewPanelWidth, LiveViewPanelHeight,
			ProcessedThermalImage, IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, FixedAspectRatio);

	}

	// Is the dual color palette enabled
	if (DualColorPaletteEnableFlag == true) {

		// Render the resizable rectangle and read its position on the texture
		DualPaletteRectPosition = GlobalVariables::OpenGLRender->RMH_OpenGL_RenderMovableRectangle(1, "Palette", 
			ROISelectedColorR, ROISelectedColorG, ROISelectedColorB, ROIPassiveColorR, ROIPassiveColorG, ROIPassiveColorB, false);

	}

	// Render the number of active ROI rectangles
	for (i = 0; i < NumOfActiveLiveViewROIs; i++) {

		// Render the resizable ROI rectangle - with active order and read the ROI position
		ROIRectanglePositions[ActiveROIRenderingOrder[i]] = GlobalVariables::OpenGLRender->RMH_OpenGL_RenderMovableRectangle(
			ActiveROIRenderingOrder[i] + 3, "ROI " + std::to_string(ActiveROIRenderingOrder[i] + 1),
			ROISelectedColorR, ROISelectedColorG, ROISelectedColorB, ROIPassiveColorR, ROIPassiveColorG, ROIPassiveColorB, false);

		// Render the ROI maximum temperature crosshair and label
		GlobalVariables::OpenGLRender->RMH_OpenGL_RenderCrossHairWithLabel(
			ROIAreaPixelValues[ActiveROIRenderingOrder[i]].ROIMaxPixelWidth,
			ROIAreaPixelValues[ActiveROIRenderingOrder[i]].ROIMaxPixelHeight, true,
			GlobalVariables::ROIMaxTempLabels[ActiveROIRenderingOrder[i]],
			MaxCrosshairColorR, MaxCrosshairColorG, MaxCrosshairColorB);

		// Render the ROI minimum temperature crosshair and label
		GlobalVariables::OpenGLRender->RMH_OpenGL_RenderCrossHairWithLabel(
			ROIAreaPixelValues[ActiveROIRenderingOrder[i]].ROIMinPixelWidth,
			ROIAreaPixelValues[ActiveROIRenderingOrder[i]].ROIMinPixelHeight, true,
			GlobalVariables::ROIMinTempLabels[ActiveROIRenderingOrder[i]],
			MinCrosshairColorR, MinCrosshairColorG, MinCrosshairColorB);

	}

	// Render the number of active temperature measurements
	for (i = 0; i < NumOfActiveLiveViewTempMeas; i++) {

		// Render the position-adjustable temperature measurement crosshair with label
		TempMeasPositions[ActiveTempMeasRenderingOrder[i]] = GlobalVariables::OpenGLRender->RMH_OpenGL_RenderMovableCrossHairWithLabel(
			ActiveTempMeasRenderingOrder[i] + 1, 
			"TM" + (ActiveTempMeasRenderingOrder[i] + 1).ToString() + ": " + GlobalVariables::TempMeasurementsLabels[ActiveTempMeasRenderingOrder[i]],
			TempMeasCrosshairSelectedColorR, TempMeasCrosshairSelectedColorG, TempMeasCrosshairSelectedColorB,
			TempMeasCrosshairPassiveColorR, TempMeasCrosshairPassiveColorG, TempMeasCrosshairPassiveColorB);

	}

	// Render the number of active temperature lines
	for (i = 0; i < NumOfActiveLiveViewLines; i++) {

		// Render the position-adjustable temperature lines on the live view stream
		TempLinesPositions[ActiveTempLineRenderingOrder[i]] = GlobalVariables::OpenGLRender->RMH_OpenGL_RenderMovableLine(
			ActiveTempLineRenderingOrder[i] + 1, 2,
			TempLinesSelectedColorR, TempLinesSelectedColorG, TempLinesSelectedColorB, 
			TempLinesPassiveColorR, TempLinesPassiveColorG, TempLinesPassiveColorB);

		// Check the live view rotation setting
		if (GlobalVariables::OpenGLRender->RMH_LiveView_GetRotation() == 0) {

			// Render the line maximum temperature crosshair and label
			GlobalVariables::OpenGLRender->RMH_OpenGL_RenderCrossHairWithLabel(
				TempLinesMaxTempValueXCoordinate[ActiveTempLineRenderingOrder[i]],
				TempLinesMaxTempValueYCoordinate[ActiveTempLineRenderingOrder[i]],
				true, GlobalVariables::TempLinesMaxLabels[ActiveTempLineRenderingOrder[i]],
				MaxCrosshairColorR, MaxCrosshairColorG, MaxCrosshairColorB);

			// Render the line minimum temperature crosshair and label
			GlobalVariables::OpenGLRender->RMH_OpenGL_RenderCrossHairWithLabel(
				TempLinesMinTempValueXCoordinate[ActiveTempLineRenderingOrder[i]],
				TempLinesMinTempValueYCoordinate[ActiveTempLineRenderingOrder[i]],
				true, GlobalVariables::TempLinesMinLabels[ActiveTempLineRenderingOrder[i]],
				MinCrosshairColorR, MinCrosshairColorG, MinCrosshairColorB);

		}
		if (GlobalVariables::OpenGLRender->RMH_LiveView_GetRotation() == 90) {

			// Render the line maximum temperature crosshair and label
			GlobalVariables::OpenGLRender->RMH_OpenGL_RenderCrossHairWithLabel(
				LiveViewNativeImageWidth - ((double)TempLinesMaxTempValueYCoordinate[ActiveTempLineRenderingOrder[i]]) * LiveViewNativeImageAspectRatio,
				(double)TempLinesMaxTempValueXCoordinate[ActiveTempLineRenderingOrder[i]] / LiveViewNativeImageAspectRatio,
				true, GlobalVariables::TempLinesMaxLabels[ActiveTempLineRenderingOrder[i]],
				MaxCrosshairColorR, MaxCrosshairColorG, MaxCrosshairColorB);

			// Render the line minimum temperature crosshair and label
			GlobalVariables::OpenGLRender->RMH_OpenGL_RenderCrossHairWithLabel(
				LiveViewNativeImageWidth - ((double)TempLinesMinTempValueYCoordinate[ActiveTempLineRenderingOrder[i]]) * LiveViewNativeImageAspectRatio,
				(double)TempLinesMinTempValueXCoordinate[ActiveTempLineRenderingOrder[i]] / LiveViewNativeImageAspectRatio,
				true, GlobalVariables::TempLinesMinLabels[ActiveTempLineRenderingOrder[i]],
				MinCrosshairColorR, MinCrosshairColorG, MinCrosshairColorB);

		}
		if (GlobalVariables::OpenGLRender->RMH_LiveView_GetRotation() == 180) {

			// Render the line maximum temperature crosshair and label
			GlobalVariables::OpenGLRender->RMH_OpenGL_RenderCrossHairWithLabel(
				LiveViewNativeImageWidth - (double)TempLinesMaxTempValueXCoordinate[ActiveTempLineRenderingOrder[i]],
				LiveViewNativeImageHeight - (double)TempLinesMaxTempValueYCoordinate[ActiveTempLineRenderingOrder[i]],
				true, GlobalVariables::TempLinesMaxLabels[ActiveTempLineRenderingOrder[i]],
				MaxCrosshairColorR, MaxCrosshairColorG, MaxCrosshairColorB);

			// Render the line minimum temperature crosshair and label
			GlobalVariables::OpenGLRender->RMH_OpenGL_RenderCrossHairWithLabel(
				LiveViewNativeImageWidth - (double)TempLinesMinTempValueXCoordinate[ActiveTempLineRenderingOrder[i]],
				LiveViewNativeImageHeight - (double)TempLinesMinTempValueYCoordinate[ActiveTempLineRenderingOrder[i]],
				true, GlobalVariables::TempLinesMinLabels[ActiveTempLineRenderingOrder[i]],
				MinCrosshairColorR, MinCrosshairColorG, MinCrosshairColorB);

		}
		if (GlobalVariables::OpenGLRender->RMH_LiveView_GetRotation() == 270) {

			// Render the line maximum temperature crosshair and label
			GlobalVariables::OpenGLRender->RMH_OpenGL_RenderCrossHairWithLabel(
				(double)TempLinesMaxTempValueYCoordinate[ActiveTempLineRenderingOrder[i]] * LiveViewNativeImageAspectRatio,
				LiveViewNativeImageHeight - (double)TempLinesMaxTempValueXCoordinate[ActiveTempLineRenderingOrder[i]] / LiveViewNativeImageAspectRatio,
				true, GlobalVariables::TempLinesMaxLabels[ActiveTempLineRenderingOrder[i]],
				MaxCrosshairColorR, MaxCrosshairColorG, MaxCrosshairColorB);

			// Render the line minimum temperature crosshair and label
			GlobalVariables::OpenGLRender->RMH_OpenGL_RenderCrossHairWithLabel(
				(double)TempLinesMinTempValueYCoordinate[ActiveTempLineRenderingOrder[i]] * LiveViewNativeImageAspectRatio,
				LiveViewNativeImageHeight - (double)TempLinesMinTempValueXCoordinate[ActiveTempLineRenderingOrder[i]] / LiveViewNativeImageAspectRatio,
				true, GlobalVariables::TempLinesMinLabels[ActiveTempLineRenderingOrder[i]],
				MinCrosshairColorR, MinCrosshairColorG, MinCrosshairColorB);

		}

	}

	// Is maximum temperature tracking enabled
	if (MaxTempTrackingEnableFlag == true) {

		// Render the maximum temperature crosshair with label on the live view texture
		GlobalVariables::OpenGLRender->RMH_OpenGL_RenderCrossHairWithLabel(
			IRCamera.Tmax_X, IRCamera.Tmax_Y, true, 
			GlobalVariables::MaximumTempLabel, 
			MaxCrosshairColorR, MaxCrosshairColorG, MaxCrosshairColorB);

	}

	// Is minimum temperature tracking enabled
	if (MinTempTrackingEnableFlag == true) {

		// Render the minimum temperature crosshair with label on the live view texture
		GlobalVariables::OpenGLRender->RMH_OpenGL_RenderCrossHairWithLabel(
			IRCamera.Tmin_X, IRCamera.Tmin_Y, true,
			GlobalVariables::MinimumTempLabel, 
			MinCrosshairColorR, MinCrosshairColorG, MinCrosshairColorB);

	}

	// Is center temperature tracking enabled
	if (CenterTempTrackingEnableFlag == true) {

		// Render the minimum temperature crosshair with label on the live view texture
		GlobalVariables::OpenGLRender->RMH_OpenGL_RenderCrossHairCenterLabel(
			IRCamera.FrameWidth * 0.5, ((IRCamera.FrameHeight - IRCamera.FrameMetadataSize) * 0.5),
			GlobalVariables::CenterTempLabel, 
			CenterCrosshairColorR, CenterCrosshairColorG, CenterCrosshairColorB);

	}

	// If mouse cursor temperature tracking is enabled
	if (CursorTempTrackEnableFlag == true) {

		// Render the mouse cursor temperature tracking label
		LiveViewCursorTrackPos = GlobalVariables::OpenGLRender->RMH_OpenGL_RenderMouseCursorLabel(GlobalVariables::MouseCursorTempLabel, CommonLabelColorR, CommonLabelColorG, CommonLabelColorB);

	}

	// Is live view split view enabled
	if (LiveViewSplitViewEnableFlag == true) {

		// Render the resizable rectangle for setting the live view zoom
		ZoomROIRectanglePositions = GlobalVariables::OpenGLRender->RMH_OpenGL_RenderMovableRectangle(2, "Zoom",
			ROISelectedColorR, ROISelectedColorG, ROISelectedColorB, ROIPassiveColorR, ROIPassiveColorG, ROIPassiveColorB, true);

	}
	
	// Mark the end of a live view OpenGL rendering sequence
	GlobalVariables::OpenGLRender->RMH_OpenGL_RenderingFinishedMark();

	// Is the live view histogram panel enabled
	if (LiveViewHistogramEnableFlag == true && LiveViewHistogramDataReadyFlag == true) {

		// Render the live view histogram in the histogram panel
		GlobalVariables::OpenGLHistogram->RMH_OpenGL_RenderHistogram(HistogramPanelWidth, HistogramPanelHeight);

		// Reset the "Histogram data is ready for rendering" flag
		LiveViewHistogramDataReadyFlag = false;

	}

	// Is live view split view enabled
	if (LiveViewSplitViewEnableFlag == true) {

		// If live view ultra resolution mode is enabled
		if (UltraResolutionEnableFlag == true) {

			// Is the ultra resolution image data finished processing and ready
			if (UltraResolutionImageDataReadyZoomFlag == true) {

				// Render the latest processed ultra resolution image data in the live view zoom texture panel 
				GlobalVariables::LiveViewZoomWindowRender->RMH_LiveView_RenderZoomWindowUltraResolution(GlobalVariables::GlobalLiveViewZoomPanel->Width, GlobalVariables::GlobalLiveViewZoomPanel->Height,
					PrecessedUltraResolutionImage, IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize,
					IRCamera.FrameWidth * UltraResolutionScaleFactor, (IRCamera.FrameHeight - IRCamera.FrameMetadataSize) * UltraResolutionScaleFactor, FixedAspectRatio,
					ZoomROIRectanglePositions.RectangleX0Pos, ZoomROIRectanglePositions.RectangleY0Pos, ZoomROIRectanglePositions.RectangleWidth, ZoomROIRectanglePositions.RectangleHeight,
					GlobalVariables::OpenGLRender->RMH_LiveView_GetRotation());

				// Reset the "ultra resolution zoom image" finished processing and ready flag
				UltraResolutionImageDataReadyZoomFlag = false;

			}

		}
		else {

			// Render the live view zoom window
			GlobalVariables::LiveViewZoomWindowRender->RMH_LiveView_RenderZoomWindow(GlobalVariables::GlobalLiveViewZoomPanel->Width, GlobalVariables::GlobalLiveViewZoomPanel->Height, 
				ProcessedThermalImage, IRCamera.FrameWidth, IRCamera.FrameHeight - IRCamera.FrameMetadataSize, FixedAspectRatio,
				ZoomROIRectanglePositions.RectangleX0Pos, ZoomROIRectanglePositions.RectangleY0Pos, ZoomROIRectanglePositions.RectangleWidth, ZoomROIRectanglePositions.RectangleHeight,
				GlobalVariables::OpenGLRender->RMH_LiveView_GetRotation());

		}

		//cout << ZoomROIRectanglePositions.RectangleX0Pos << endl;
		//cout << ZoomROIRectanglePositions.RectangleY0Pos << endl;
		//cout << ZoomROIRectanglePositions.RectangleWidth << endl;
		//cout << ZoomROIRectanglePositions.RectangleHeight << endl;
		//cout << endl;

		// Render the ROI maximum temperature crosshair and label
		//GlobalVariables::LiveViewZoomWindowRender->RMH_LiveView_RenderCrossHairWithLabel(
			//ZoomROIAreaPixelValues.ROIMaxPixelWidth + ZoomROIRectanglePositions.RectangleX0Pos,
			//ZoomROIAreaPixelValues.ROIMaxPixelHeight + ZoomROIRectanglePositions.RectangleX0Pos, true,
			//GlobalVariables::ZoomROIMaxTempLabels,
			//MaxCrosshairColorR, MaxCrosshairColorG, MaxCrosshairColorB);
	
		// Render the ROI minimum temperature crosshair and label
		//GlobalVariables::LiveViewZoomWindowRender->RMH_LiveView_RenderCrossHairWithLabel(
			//ZoomROIAreaPixelValues.ROIMinPixelWidth,
			//ZoomROIAreaPixelValues.ROIMinPixelHeight, true,
			//GlobalVariables::ZoomROIMinTempLabels,
			//MinCrosshairColorR, MinCrosshairColorG, MinCrosshairColorB);



		// Mark the end of a zoom window OpenGL rendering sequence
		GlobalVariables::LiveViewZoomWindowRender->RMH_OpenGL_RenderingFinishedMark();

	}
	else {

		// Reset the "ultra resolution zoom image" finished processing and ready flag
		UltraResolutionImageDataReadyZoomFlag = false;

	}

}

// ------------------------------------------------------------------------------------------ //

// ------------------ Live View Measurements In A Session File (Session Menu) ------------------ //

System::Collections::Generic::List<System::String^>^ RMH_ThermalViewer_GetLiveViewMeasurementsForSession() {

	// This routine returns the active temperature measurements (crosshairs), temperature lines and ROIs of the live view as text entries, for a session file:
	//   "TM;slot;x;y"    "LINE;slot;x0;y0;x1;y1"    "ROI;slot;x;y;width;height"
	// (slot = number of the measurement minus one, positions in image pixels)

	System::Collections::Generic::List<System::String^>^ Entries = gcnew System::Collections::Generic::List<System::String^>();

	if (GlobalVariables::OpenGLRender == nullptr) { return Entries; }

	cli::array<double>^ Values = gcnew cli::array<double>(4);
	System::Globalization::CultureInfo^ Culture = System::Globalization::CultureInfo::InvariantCulture;

	for (int s = 0; s < _MaxNumberOfMovableCrosshairs; s++) {
		if (ActiveTempMeasEnableFlags[s] == true && GlobalVariables::OpenGLRender->RMH_OpenGL_GetMovableObjectPosition(0, s + 1, Values) == true) {
			Entries->Add("TM;" + s.ToString(Culture) + ";" + Values[0].ToString("R", Culture) + ";" + Values[1].ToString("R", Culture));
		}
	}

	for (int s = 0; s < _MaxNumberOfMovableLines; s++) {
		if (ActiveTempLineEnableFlags[s] == true && GlobalVariables::OpenGLRender->RMH_OpenGL_GetMovableObjectPosition(1, s + 1, Values) == true) {
			Entries->Add("LINE;" + s.ToString(Culture) + ";" + Values[0].ToString("R", Culture) + ";" + Values[1].ToString("R", Culture) + ";" + Values[2].ToString("R", Culture) + ";" + Values[3].ToString("R", Culture));
		}
	}

	// The ROI rendering order is slot + 3 (1 = color palette ROI, 2 = zoom ROI)
	for (int s = 0; s < _MaxNumberOfMovableRectangles - _NumberOfNonMainLiveViewROIs; s++) {
		if (ActiveROIEnableFlags[s] == true && GlobalVariables::OpenGLRender->RMH_OpenGL_GetMovableObjectPosition(2, s + 3, Values) == true) {
			Entries->Add("ROI;" + s.ToString(Culture) + ";" + Values[0].ToString("R", Culture) + ";" + Values[1].ToString("R", Culture) + ";" + Values[2].ToString("R", Culture) + ";" + Values[3].ToString("R", Culture));
		}
	}

	return Entries;

}

int RMH_ThermalViewer_SetLiveViewMeasurementsFromSession(System::Collections::Generic::List<System::String^>^ Entries) {

	// This routine replaces the temperature measurements, temperature lines and ROIs of the live view with those of a session file (see
	// RMH_ThermalViewer_GetLiveViewMeasurementsForSession). They are created with the normal Add routines (so menus, button colors and counters are right) and
	// the unwanted slots are deleted again, so a measurement keeps its number (TM3 stays TM3). Returns the number of objects that were set.

	if (Entries == nullptr || GlobalVariables::OpenGLRender == nullptr) { return 0; }

	const int NumberOfROISlots = _MaxNumberOfMovableRectangles - _NumberOfNonMainLiveViewROIs;

	System::Globalization::CultureInfo^ Culture = System::Globalization::CultureInfo::InvariantCulture;

	// Wanted slots and their positions
	cli::array<bool>^ WantTM = gcnew cli::array<bool>(_MaxNumberOfMovableCrosshairs);
	cli::array<bool>^ WantLine = gcnew cli::array<bool>(_MaxNumberOfMovableLines);
	cli::array<bool>^ WantROI = gcnew cli::array<bool>(NumberOfROISlots);
	cli::array<cli::array<double>^>^ TMValues = gcnew cli::array<cli::array<double>^>(_MaxNumberOfMovableCrosshairs);
	cli::array<cli::array<double>^>^ LineValues = gcnew cli::array<cli::array<double>^>(_MaxNumberOfMovableLines);
	cli::array<cli::array<double>^>^ ROIValues = gcnew cli::array<cli::array<double>^>(NumberOfROISlots);

	for (int e = 0; e < Entries->Count; e++) {

		cli::array<System::String^>^ Parts = Entries[e]->Split(';');
		if (Parts->Length < 4) { continue; }

		int Slot = -1;
		if (System::Int32::TryParse(Parts[1], System::Globalization::NumberStyles::Integer, Culture, Slot) == false || Slot < 0) { continue; }

		int NumberCount = Parts->Length - 2;
		cli::array<double>^ Numbers = gcnew cli::array<double>(4);
		bool NumbersOK = true;

		for (int n = 0; n < NumberCount && n < 4; n++) {
			double Parsed = 0.0;
			if (System::Double::TryParse(Parts[2 + n], System::Globalization::NumberStyles::Float, Culture, Parsed) == false) { NumbersOK = false; }
			Numbers[n] = Parsed;
		}

		if (NumbersOK == false) { continue; }

		if (Parts[0] == "TM" && NumberCount == 2 && Slot < _MaxNumberOfMovableCrosshairs) { WantTM[Slot] = true; TMValues[Slot] = Numbers; }
		else if (Parts[0] == "LINE" && NumberCount == 4 && Slot < _MaxNumberOfMovableLines) { WantLine[Slot] = true; LineValues[Slot] = Numbers; }
		else if (Parts[0] == "ROI" && NumberCount == 4 && Slot < NumberOfROISlots) { WantROI[Slot] = true; ROIValues[Slot] = Numbers; }

	}

	// Remove what is on the live view now
	RMH_ThermalViewer_DeleteAllTemperatureMeasurementFromLiveView();
	RMH_ThermalViewer_DeleteAllRegionOfInterestBoxFromLiveView();
	RMH_ThermalViewer_DeleteAllTemperatureLinesFromLiveView();

	int SetCount = 0;

	// Temperature measurements: add up to the highest wanted slot, delete the slots in between that are not wanted, then set the positions
	int Highest = -1;
	for (int s = 0; s < _MaxNumberOfMovableCrosshairs; s++) { if (WantTM[s] == true) { Highest = s; } }
	for (int s = 0; s <= Highest; s++) { RMH_ThermalViewer_AddTemperatureMeasurementToLiveView(); }
	for (int s = 0; s <= Highest; s++) { if (WantTM[s] == false) { RMH_ThermalViewer_DeleteTemperatureMeasurementFromLiveView(GlobalVariables::GlobaldeleteTempLabelToolStripMenuItem->DropDownItems[s]); } }
	for (int s = 0; s <= Highest; s++) { if (WantTM[s] == true && GlobalVariables::OpenGLRender->RMH_OpenGL_SetMovableObjectPosition(0, s + 1, TMValues[s]) == true) { SetCount++; } }

	// Temperature lines
	Highest = -1;
	for (int s = 0; s < _MaxNumberOfMovableLines; s++) { if (WantLine[s] == true) { Highest = s; } }
	for (int s = 0; s <= Highest; s++) { RMH_ThermalViewer_AddTemperatureLineToLiveView(); }
	for (int s = 0; s <= Highest; s++) { if (WantLine[s] == false) { RMH_ThermalViewer_DeleteTemperatureLineFromLiveView(GlobalVariables::GlobaldeleteLineToolStripMenuItem->DropDownItems[s]); } }
	for (int s = 0; s <= Highest; s++) { if (WantLine[s] == true && GlobalVariables::OpenGLRender->RMH_OpenGL_SetMovableObjectPosition(1, s + 1, LineValues[s]) == true) { SetCount++; } }

	// ROIs
	Highest = -1;
	for (int s = 0; s < NumberOfROISlots; s++) { if (WantROI[s] == true) { Highest = s; } }
	for (int s = 0; s <= Highest; s++) { RMH_ThermalViewer_AddRegionOfInterestBoxToLiveView(); }
	for (int s = 0; s <= Highest; s++) { if (WantROI[s] == false) { RMH_ThermalViewer_DeleteRegionOfInterestBoxFromLiveView(GlobalVariables::GlobaldeleteROIToolStripMenuItem->DropDownItems[s]); } }
	for (int s = 0; s <= Highest; s++) { if (WantROI[s] == true && GlobalVariables::OpenGLRender->RMH_OpenGL_SetMovableObjectPosition(2, s + 3, ROIValues[s]) == true) { SetCount++; } }

	return SetCount;

}

// ------------- Plot Data Set Sources And Temperature Tracking In A Session File ------------- //

System::Collections::Generic::List<System::String^>^ RMH_ThermalViewer_GetPlotDataSetSourcesForSession() {

	// This routine returns the selected data source of every 'Temperature Plot Data Set Settings' data set (Data Set Source ComboBox) as text entries, for a
	// session file: "slot;index;name" (slot = data set number minus one, name = the text of the source). The name is saved as well, so the source is found
	// again even when the list of sources has another order in another program version.

	System::Collections::Generic::List<System::String^>^ Entries = gcnew System::Collections::Generic::List<System::String^>();

	if (GlobalVariables::Plot2DDataSetComboBoxs == nullptr) { return Entries; }

	for (unsigned int i = 0; i < _2DPlotMaxNumberOfDataSets; i++) {

		System::Windows::Forms::ComboBox^ SourceComboBox = GlobalVariables::Plot2DDataSetComboBoxs[i];
		if (SourceComboBox == nullptr || SourceComboBox->SelectedIndex < 0) { continue; }

		Entries->Add(i.ToString(System::Globalization::CultureInfo::InvariantCulture) + ";" + SourceComboBox->SelectedIndex.ToString(System::Globalization::CultureInfo::InvariantCulture) + ";" +
			SourceComboBox->GetItemText(SourceComboBox->SelectedItem));

	}

	return Entries;

}

int RMH_ThermalViewer_SetPlotDataSetSourcesFromSession(System::Collections::Generic::List<System::String^>^ Entries) {

	// This routine sets the Data Set Source of the data sets to those of a session file (see RMH_ThermalViewer_GetPlotDataSetSourcesForSession). The source is
	// found by its name first, then by its index. The data source of the 2D plot (and so of the data logging) is always set, also when the ComboBox shows the
	// source already or is not enabled at the moment. Returns the number of data sets that were set.

	if (Entries == nullptr || GlobalVariables::Plot2DDataSetComboBoxs == nullptr) { return 0; }

	System::Globalization::CultureInfo^ Culture = System::Globalization::CultureInfo::InvariantCulture;
	int SetCount = 0;

	for (int e = 0; e < Entries->Count; e++) {

		cli::array<System::String^>^ Parts = Entries[e]->Split(gcnew cli::array<wchar_t>{ ';' }, 3);
		if (Parts->Length < 2) { continue; }

		int Slot = -1;
		int SavedIndex = -1;
		if (System::Int32::TryParse(Parts[0], System::Globalization::NumberStyles::Integer, Culture, Slot) == false || Slot < 0 || Slot >= (int)_2DPlotMaxNumberOfDataSets) { continue; }
		System::Int32::TryParse(Parts[1], System::Globalization::NumberStyles::Integer, Culture, SavedIndex);

		System::Windows::Forms::ComboBox^ SourceComboBox = GlobalVariables::Plot2DDataSetComboBoxs[Slot];
		if (SourceComboBox == nullptr) { continue; }

		// The index of the source: by name when the file has the name, else the saved index
		int WantedIndex = -1;

		if (Parts->Length >= 3 && Parts[2]->Length > 0) {

			for (int k = 0; k < SourceComboBox->Items->Count; k++) {
				if (SourceComboBox->GetItemText(SourceComboBox->Items[k]) == Parts[2]) { WantedIndex = k; break; }
			}

		}

		if (WantedIndex < 0 && SavedIndex >= 0 && SavedIndex < SourceComboBox->Items->Count) { WantedIndex = SavedIndex; }
		if (WantedIndex < 0) { continue; }

		// Show the source (this runs the ComboBox event, which sets the data source of the plot as well)
		if (SourceComboBox->SelectedIndex != WantedIndex) { SourceComboBox->SelectedIndex = WantedIndex; }

		// Set the data source of the plot also when the ComboBox event did not run
		RMH_ThermalViewer_Change2DPlotDataSetSource(SourceComboBox);

		SetCount++;

	}

	// The legend of the 2D plot shows the names of the sources
	if (TempMeasGUIReadyFlag == true) { RMH_ThermalViewer_Update2DPlotLegendLabels(); }

	return SetCount;

}

System::Collections::Generic::List<System::String^>^ RMH_ThermalViewer_GetTemperatureTrackingForSession() {

	// This routine returns the state of the live view tracking buttons (maximum, minimum, center temperature and mouse cursor temperature) for a session
	// file as "name;0 or 1" entries.

	System::Collections::Generic::List<System::String^>^ Entries = gcnew System::Collections::Generic::List<System::String^>();

	Entries->Add(System::String::Concat("MAX;", MaxTempTrackingEnableFlag == true ? "1" : "0"));
	Entries->Add(System::String::Concat("MIN;", MinTempTrackingEnableFlag == true ? "1" : "0"));
	Entries->Add(System::String::Concat("CENTER;", CenterTempTrackingEnableFlag == true ? "1" : "0"));
	Entries->Add(System::String::Concat("CURSOR;", CursorTempTrackEnableFlag == true ? "1" : "0"));

	return Entries;

}

int RMH_ThermalViewer_SetTemperatureTrackingFromSession(System::Collections::Generic::List<System::String^>^ Entries) {

	// This routine sets the live view tracking buttons (maximum, minimum, center and mouse cursor temperature) to the state of a session file. A toggle routine is
	// only called when the state is different, so the button border and the tracking work as after a click on the button. Returns the number of buttons that were set.

	if (Entries == nullptr) { return 0; }

	int SetCount = 0;

	for (int e = 0; e < Entries->Count; e++) {

		cli::array<System::String^>^ Parts = Entries[e]->Split(';');
		if (Parts->Length != 2) { continue; }

		bool Wanted = (Parts[1] == "1");

		if (Parts[0] == "MAX" && GlobalVariables::GlobalMaxTempTrackButton != nullptr) {
			if (MaxTempTrackingEnableFlag != Wanted) { RMH_ThermalViewer_ToggleMaximumTempTracking(); }
			SetCount++;
		}
		else if (Parts[0] == "MIN" && GlobalVariables::GlobalMinTempTrackButton != nullptr) {
			if (MinTempTrackingEnableFlag != Wanted) { RMH_ThermalViewer_ToggleMinimumTempTracking(); }
			SetCount++;
		}
		else if (Parts[0] == "CENTER" && GlobalVariables::GlobalCenterTempTrackButton != nullptr) {
			if (CenterTempTrackingEnableFlag != Wanted) { RMH_ThermalViewer_ToggleCenterTempTracking(); }
			SetCount++;
		}
		else if (Parts[0] == "CURSOR" && GlobalVariables::GlobalCursorTempTrackButton != nullptr && GlobalVariables::OpenGLRender != nullptr) {
			if (CursorTempTrackEnableFlag != Wanted) { RMH_ThermalViewer_ToggleMouseCursorTempTracking(); }
			SetCount++;
		}

	}

	return SetCount;

}


// ------- Live View Palette And Histogram Settings (Buttons And Context Menu Items) In A Session File ------- //

static void RMH_ThermalViewer_SessionTogglePaletteInversion(int MenuTag) {

	// This routine runs the same routine as the 'Invert ...' context menu items of the live view. The routine only needs the identification tag of the
	// menu item (0 = live view palette, 1 = dual palette, 2 = colorbar background palette) and toggles the matching inversion flag

	System::Windows::Forms::ToolStripMenuItem^ InvertItem = gcnew System::Windows::Forms::ToolStripMenuItem();
	InvertItem->Tag = MenuTag.ToString(System::Globalization::CultureInfo::InvariantCulture);

	RMH_ColorPalette_InvertColorPalettes(InvertItem);

}

System::Collections::Generic::List<System::String^>^ RMH_ThermalViewer_GetLiveViewSettingsForSession() {

	// This routine returns the live view settings that are switched by buttons and context menu items as "name;value" entries, for a session file. The control
	// walker of the session file only sees check boxes, number boxes, drop-down lists, track bars and text boxes, so these settings are saved here:
	//   DUALPALETTE (0/1)  dual color palette button          INVERTLIVE / INVERTDUAL / INVERTBAR (0/1)  'Invert ...' palette context menu items
	//   LIVERANGE / DUALRANGE (0/1)  colorbar range scaling of the live view palette / the dual palette
	//   HIST (0/1)  histogram button     HISTSOURCE (tag)  histogram source     HISTBINS (number)  number of bins
	//   HISTPALETTE (0 = live view palette, 1 = dual palette)     HISTRANGED (1 = ranged palette, 0 = full palette)

	System::Collections::Generic::List<System::String^>^ Entries = gcnew System::Collections::Generic::List<System::String^>();
	System::Globalization::CultureInfo^ Culture = System::Globalization::CultureInfo::InvariantCulture;

	Entries->Add(System::String::Concat("DUALPALETTE;", DualColorPaletteEnableFlag == true ? "1" : "0"));
	Entries->Add(System::String::Concat("INVERTLIVE;", InvertLiveViewPaletteFlag == true ? "1" : "0"));
	Entries->Add(System::String::Concat("INVERTDUAL;", InvertLiveViewDualPaletteFlag == true ? "1" : "0"));
	Entries->Add(System::String::Concat("INVERTBAR;", InvertColorBarBackgroundPaletteFlag == true ? "1" : "0"));
	Entries->Add(System::String::Concat("LIVERANGE;", LiveViewPaletteRangeScalingEnableFlag == true ? "1" : "0"));
	Entries->Add(System::String::Concat("DUALRANGE;", DualPaletteRangeScalingEnableFlag == true ? "1" : "0"));
	Entries->Add(System::String::Concat("HIST;", LiveViewHistogramEnableFlag == true ? "1" : "0"));
	int SourceTagValue = (int)HistogramDataSourceTag;
	Entries->Add(System::String::Concat("HISTSOURCE;", SourceTagValue.ToString(Culture)));
	Entries->Add(System::String::Concat("HISTPALETTE;", HistogramDualOrLiveViewPaletteFlag == true ? "1" : "0"));
	Entries->Add(System::String::Concat("HISTRANGED;", HistogramShowRangedPaletteFlag == true ? "1" : "0"));

	if (GlobalVariables::OpenGLHistogram != nullptr) {
		int NumberOfBinsValue = (int)GlobalVariables::OpenGLHistogram->RMH_OpenGL_GetHistogramNumberOfBins();
		Entries->Add(System::String::Concat("HISTBINS;", NumberOfBinsValue.ToString(Culture)));
	}

	return Entries;

}

int RMH_ThermalViewer_SetLiveViewSettingsFromSession(System::Collections::Generic::List<System::String^>^ Entries) {

	// This routine sets the live view settings of a session file (see RMH_ThermalViewer_GetLiveViewSettingsForSession). The buttons and menu items toggle their setting,
	// so a toggle routine is only called when the setting is different - the live view then shows the same as after a click. An entry that is not in the file is left as it
	// is (older session files), and a setting whose button is disabled at the moment (for example the histogram while no camera is connected) is skipped. The dual color palette
	// button (DUALPALETTE) is handled by the main window, because its routine belongs to the live view tools form. Returns the number of settings that were set.

	if (Entries == nullptr) { return 0; }

	System::Globalization::CultureInfo^ Culture = System::Globalization::CultureInfo::InvariantCulture;
	System::Collections::Generic::Dictionary<System::String^, System::String^>^ Settings = gcnew System::Collections::Generic::Dictionary<System::String^, System::String^>();

	for (int e = 0; e < Entries->Count; e++) {

		cli::array<System::String^>^ Parts = Entries[e]->Split(';');
		if (Parts->Length != 2) { continue; }

		Settings[Parts[0]] = Parts[1];

	}

	int SetCount = 0;
	System::String^ Value = nullptr;
	bool PalettesReady = (GlobalVariables::OpenGLColorBar != nullptr && GlobalVariables::OpenGLHistogram != nullptr);

	// Colorbar range scaling (these menu items only set a flag)
	if (Settings->TryGetValue("LIVERANGE", Value) == true) { LiveViewPaletteRangeScalingEnableFlag = (Value == "1"); SetCount++; }
	if (Settings->TryGetValue("DUALRANGE", Value) == true) { DualPaletteRangeScalingEnableFlag = (Value == "1"); SetCount++; }

	// Inverted palettes (the routine of the menu items updates the histogram and the colorbar as well)
	if (PalettesReady == true) {

		if (Settings->TryGetValue("INVERTLIVE", Value) == true) {
			if ((Value == "1") != InvertLiveViewPaletteFlag) { RMH_ThermalViewer_SessionTogglePaletteInversion(0); }
			SetCount++;
		}

		if (Settings->TryGetValue("INVERTDUAL", Value) == true) {
			if ((Value == "1") != InvertLiveViewDualPaletteFlag) { RMH_ThermalViewer_SessionTogglePaletteInversion(1); }
			SetCount++;
		}

		if (Settings->TryGetValue("INVERTBAR", Value) == true) {
			if ((Value == "1") != InvertColorBarBackgroundPaletteFlag) { RMH_ThermalViewer_SessionTogglePaletteInversion(2); }
			SetCount++;
		}

	}

	// Histogram on / off (the button can only be used when it is enabled)
	if (Settings->TryGetValue("HIST", Value) == true && GlobalVariables::GlobalShowLineHistButton != nullptr && GlobalVariables::GlobalLiveViewHistogramPanel != nullptr && GlobalVariables::GlobalShowLineHistButton->Enabled == true) {

		if ((Value == "1") != LiveViewHistogramEnableFlag) { RMH_ThermalViewer_EnableLiveViewHistogram(); }
		SetCount++;

	}

	if (GlobalVariables::OpenGLHistogram != nullptr) {

		// Number of bins
		int NumberOfBins = 0;

		if (Settings->TryGetValue("HISTBINS", Value) == true && System::Int32::TryParse(Value, System::Globalization::NumberStyles::Integer, Culture, NumberOfBins) == true && NumberOfBins > 0) {
			if (GlobalVariables::OpenGLHistogram->RMH_OpenGL_SetHistogramNumberOfBinsValue((unsigned int)NumberOfBins) == true) { SetCount++; }
		}

		// Color palette of the histogram (live view palette or dual palette, ranged or full palette) - these menu items only set a flag
		if (Settings->TryGetValue("HISTPALETTE", Value) == true) { HistogramDualOrLiveViewPaletteFlag = (Value == "1"); SetCount++; }
		if (Settings->TryGetValue("HISTRANGED", Value) == true) { HistogramShowRangedPaletteFlag = (Value == "1"); SetCount++; }

		RMH_ColorPalette_UpdateHistogramColorPaletteInvertionState();

		// Data source of the histogram: the context menu item with the saved identification tag. A line or ROI that is not on the live view (its item is disabled)
		// cannot be the source, so the source is then left as it is
		int SourceTag = -1;

		if (GlobalVariables::GlobalhistogramSourceToolStripMenuItem != nullptr && Settings->TryGetValue("HISTSOURCE", Value) == true && System::Int32::TryParse(Value, System::Globalization::NumberStyles::Integer, Culture, SourceTag) == true) {

			for (int i = 0; i < GlobalVariables::GlobalhistogramSourceToolStripMenuItem->DropDownItems->Count; i++) {

				System::Windows::Forms::ToolStripMenuItem^ SourceItem = dynamic_cast<System::Windows::Forms::ToolStripMenuItem^>(GlobalVariables::GlobalhistogramSourceToolStripMenuItem->DropDownItems[i]);
				if (SourceItem == nullptr || SourceItem->Tag == nullptr || SourceItem->Enabled == false) { continue; }

				if (System::Convert::ToString(SourceItem->Tag) == SourceTag.ToString(Culture)) {

					RMH_ThermalViewer_ChangeHistoramDataSource(SourceItem);
					RMH_ColorPalette_UpdateHistogramColorPaletteInvertionState();
					SetCount++;
					break;

				}

			}

		}

	}

	return SetCount;

}

