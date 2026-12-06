#include <gtest/gtest.h>
#include "../common.h"
#include "esphome/components/daly_bms_ble/switch/daly_switch.h"

namespace esphome::daly_bms_ble::testing {

// Exposes the protected entity action.
struct TestableDalySwitch : DalySwitch {
  using DalySwitch::write_state;
};

TEST(DalyBmsBleSwitchTest, WritesHoldingRegister) {
  TestableDalyBmsBle bms;
  TestableDalySwitch charging;
  charging.set_parent(&bms);
  charging.set_holding_register(0x0121);

  charging.write_state(true);

  ASSERT_EQ(bms.queue_size(), 1);
  EXPECT_EQ(bms.queued_function(), 0x06);
  EXPECT_EQ(bms.queued_address(), 0x0121);
  EXPECT_EQ(bms.queued_value(), 1);
  EXPECT_TRUE(charging.state);
}

TEST(DalyBmsBleSwitchTest, WritesOff) {
  TestableDalyBmsBle bms;
  TestableDalySwitch charging;
  charging.set_parent(&bms);
  charging.set_holding_register(0x00A5);

  charging.write_state(false);

  ASSERT_EQ(bms.queue_size(), 1);
  EXPECT_EQ(bms.queued_address(), 0x00A5);
  EXPECT_EQ(bms.queued_value(), 0);
}

TEST(DalyBmsBleSwitchTest, RejectsUnsupportedRegister) {
  TestableDalyBmsBle bms;
  TestableDalySwitch sw;
  sw.set_parent(&bms);
  sw.set_holding_register(DALY_REGISTER_UNSUPPORTED);

  sw.write_state(true);

  EXPECT_EQ(bms.queue_size(), 0);
  EXPECT_FALSE(sw.state);
}

TEST(DalyBmsBleSwitchTest, RejectsWithoutRegister) {
  TestableDalyBmsBle bms;
  TestableDalySwitch sw;
  sw.set_parent(&bms);

  sw.write_state(true);

  EXPECT_EQ(bms.queue_size(), 0);
}

}  // namespace esphome::daly_bms_ble::testing
