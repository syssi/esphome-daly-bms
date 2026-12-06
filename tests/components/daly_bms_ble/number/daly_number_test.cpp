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

}  // namespace esphome::daly_bms_ble::testing
