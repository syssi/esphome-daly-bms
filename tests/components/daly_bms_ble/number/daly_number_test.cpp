#include <gtest/gtest.h>
#include "../common.h"
#include "esphome/components/daly_bms_ble/number/daly_number.h"

namespace esphome::daly_bms_ble::testing {

// Exposes the protected entity action.
struct TestableDalyNumber : DalyNumber {
  using DalyNumber::control;
};

TEST(DalyBmsBleNumberTest, WritesHoldingRegister) {
  TestableDalyBmsBle bms;
  TestableDalyNumber soc;
  soc.set_parent(&bms);
  soc.set_holding_register(0x0116);
  soc.set_factor(10.0f);

  soc.control(83.4f);

  ASSERT_EQ(bms.queue_size(), 1);
  EXPECT_EQ(bms.queued_function(), 0x06);
  EXPECT_EQ(bms.queued_address(), 0x0116);
  EXPECT_EQ(bms.queued_value(), 834);
  EXPECT_NEAR(soc.state, 83.4f, 0.01f);
}

TEST(DalyBmsBleNumberTest, AppliesOffset) {
  TestableDalyBmsBle bms;
  TestableDalyNumber mos_temp;
  mos_temp.set_parent(&bms);
  mos_temp.set_holding_register(0x00A8);
  mos_temp.set_offset(40.0f);

  mos_temp.control(47.0f);

  ASSERT_EQ(bms.queue_size(), 1);
  EXPECT_EQ(bms.queued_value(), 87);
}

TEST(DalyBmsBleNumberTest, RejectsUnsupportedRegister) {
  TestableDalyBmsBle bms;
  TestableDalyNumber rated_capacity;
  rated_capacity.set_parent(&bms);
  rated_capacity.set_holding_register(DALY_REGISTER_UNSUPPORTED);
  rated_capacity.set_factor(10.0f);

  rated_capacity.control(100.0f);

  EXPECT_EQ(bms.queue_size(), 0);
  EXPECT_FALSE(rated_capacity.has_state());
}

// number.increment/number.decrement compute state +/- step in float, which can
// land just below the intended value
TEST(DalyBmsBleNumberTest, RoundsIncrementedValue) {
  TestableDalyBmsBle bms;
  TestableDalyNumber soc;
  soc.set_parent(&bms);
  soc.set_holding_register(0x0116);
  soc.set_factor(10.0f);

  soc.control(2.1f + 0.1f);

  ASSERT_EQ(bms.queue_size(), 1);
  EXPECT_EQ(bms.queued_value(), 22);
  // The published state is the written value, not the unrounded input
  EXPECT_EQ(soc.state, 22 / 10.0f);
}

TEST(DalyBmsBleNumberTest, PublishesWrittenValueWithOffset) {
  TestableDalyBmsBle bms;
  TestableDalyNumber overcurrent;
  overcurrent.set_parent(&bms);
  overcurrent.set_holding_register(0x0093);
  overcurrent.set_factor(10.0f);
  overcurrent.set_offset(30000.0f);

  overcurrent.control(105.36f);

  ASSERT_EQ(bms.queue_size(), 1);
  EXPECT_EQ(bms.queued_value(), 31054);
  EXPECT_EQ(overcurrent.state, (31054 - 30000.0f) / 10.0f);
}

TEST(DalyBmsBleNumberTest, ConvertsWithFactorAndOffset) {
  EXPECT_EQ(number_to_register_value(105.3f, 10.0f, 0.0f), 1053);
  EXPECT_EQ(number_to_register_value(-1.1f, 10.0f, 30000.0f), 29989);
  EXPECT_EQ(number_to_register_value(-40.0f, 1.0f, 40.0f), 0);
  EXPECT_EQ(number_to_register_value(45.0f, 1.0f, 40.0f), 85);
}

TEST(DalyBmsBleNumberTest, RoundsIncrementedValues) {
  EXPECT_EQ(number_to_register_value(2.1f + 0.1f, 10.0f, 0.0f), 22);
  EXPECT_EQ(number_to_register_value(2.3f + 0.1f, 10.0f, 0.0f), 24);
  EXPECT_EQ(number_to_register_value(0.7f - 0.1f, 10.0f, 0.0f), 6);
  EXPECT_EQ(number_to_register_value(2.1f - 0.1f, 10.0f, 0.0f), 20);
}

TEST(DalyBmsBleNumberTest, RoundsAllIncrementsOnTheStepGrid) {
  for (int raw = 1; raw < 65535; raw++) {
    for (int offset : {0, 30000}) {
      float state = (raw - offset) / 10.0f;
      ASSERT_EQ(number_to_register_value(state + 0.1f, 10.0f, offset), raw + 1) << "raw " << raw;
      ASSERT_EQ(number_to_register_value(state - 0.1f, 10.0f, offset), raw - 1) << "raw " << raw;
    }
  }
}

TEST(DalyBmsBleNumberTest, ClampsToRegisterRange) {
  EXPECT_EQ(number_to_register_value(-3000.1f, 10.0f, 30000.0f), 0);
  EXPECT_EQ(number_to_register_value(7000.0f, 10.0f, 0.0f), 65535);
}

}  // namespace esphome::daly_bms_ble::testing
