// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace ember {
inline constexpr std::array<double,5> gainStepsDb{1,3,5,7,10};
inline double gainStepDb(int index) {
    return gainStepsDb[static_cast<std::size_t>(std::clamp(index,0,4))];
}
// Relative detents preserve previously recalled or automated fractional dB
// values. The user can increase and decrease by exactly the selected step,
// except at the safety limits of the original parameter range.
inline double gainDetent(double origin,double attempted,double step,double lo,double hi) {
    return std::clamp(origin+std::round((attempted-origin)/step)*step,lo,hi);
}
inline double gainIncrement(double current,int direction,double step,double lo,double hi) {
    return std::clamp(current+(direction>0?step:-step),lo,hi);
}
}
