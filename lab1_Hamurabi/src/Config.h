#pragma once

namespace hammurabi::config {

inline constexpr int kTotalYears = 10;

inline constexpr int kStartPopulation = 100;
inline constexpr double kStartGrain = 2800.0;
inline constexpr int kStartAcres = 1000;

inline constexpr int kMinLandPrice = 17;
inline constexpr int kMaxLandPrice = 26;
inline constexpr double kFoodPerCitizen = 20.0;
inline constexpr int kMaxAcresPerCitizen = 10;
inline constexpr double kSeedPerAcre = 0.5;

inline constexpr int kMinYield = 1;
inline constexpr int kMaxYield = 6;
inline constexpr double kRatShare = 0.07;
inline constexpr double kFamineLossShare = 0.45;
inline constexpr double kPlagueChance = 0.15;
inline constexpr int kMaxArrivals = 50;
inline constexpr double kArrivalBaseGrain = 600.0;

inline constexpr long long kMaxInputValue = 1000000;

}
