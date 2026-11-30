// chartboost ads, from bl_chartboost.cpp. empty in this build.
#pragma once

#include "bl.h"

void blChartboost_showInterstitial();
void blChartboost_showInterstitialMainMenu();
void blChartboost_showMoreApps();
void blChartboost_showInterstitialGameLaunch();
void blChartboost_showInterstitialBankLaunch();
void blChartboost_showInterstitialStoreLaunch();
void blChartboost_showInterstitialTJClosed();
void blChartboost_showInterstitialIAPCancelledInStore();
void blChartboost_showInterstitialTutorialStart();
void blChartboost_showInterstitialTutorialEnd();
void blChartboost_cacheInterstitial();
void blChartboost_cacheInterstitial(const char* location);
void blChartboost_cacheInterstitialMainMenu();
void blChartboost_cacheInterstitialGameLaunch();
void blChartboost_cacheInterstitialStoreLaunch();
void blChartboost_cacheInterstitialMoreApps();
void blChartboost_cacheInterstitialBankLaunch();
void blChartboost_cacheInterstitialTJClosed();
void blChartboost_cacheInterstitialIAPCancelledInStore();
void blChartboost_cacheInterstitialTutorialStart();
void blChartboost_cacheInterstitialTutorialEnd();
bool blChartboost_HasMoreApps();
void blChartboost_Init();
bool blshouldRequestInterstitial(const char* location);
void bldidFailToLoadInterstitial(const char* location);
bool blshouldDisplayInterstitial(const char* location);
