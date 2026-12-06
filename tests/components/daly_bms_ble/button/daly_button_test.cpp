#include <gtest/gtest.h>
#include "../common.h"
#include "esphome/components/daly_bms_ble/button/daly_button.h"

namespace esphome::daly_bms_ble::testing {

// Exposes the protected entity action.
struct TestableDalyButton : DalyButton {
  using DalyButton::press_action;
};

TEST(DalyBmsBleButtonTest, SendsCommand) {
  TestableDalyBmsBle bms;
  TestableDalyButton retrieve_settings;
  retrieve_settings.set_parent(&bms);
  retrieve_settings.set_function(0x03);
  retrieve_settings.add_command(0x0100, 0x0051);

  retrieve_settings.press_action();

  ASSERT_EQ(bms.queue_size(), 1);
  EXPECT_EQ(bms.queued_function(), 0x03);
  EXPECT_EQ(bms.queued_address(), 0x0100);
  EXPECT_EQ(bms.queued_value(), 0x0051);
}

TEST(DalyBmsBleButtonTest, SendsAllCommandsInOrder) {
  TestableDalyBmsBle bms;
  TestableDalyButton reset_current;
  reset_current.set_parent(&bms);
  reset_current.set_function(0x06);
  reset_current.add_command(0x00F2, 0x0001);
  reset_current.add_command(0x00F3, 30000);

  reset_current.press_action();

  ASSERT_EQ(bms.queue_size(), 2);
  EXPECT_EQ(bms.queued_address(), 0x00F2);
  EXPECT_EQ(bms.queued_value(), 0x0001);
  bms.advance_command_queue_();
  EXPECT_EQ(bms.queued_address(), 0x00F3);
  EXPECT_EQ(bms.queued_value(), 30000);
}

TEST(DalyBmsBleButtonTest, RejectsWithoutCommands) {
  TestableDalyBmsBle bms;
  TestableDalyButton factory_reset;
  factory_reset.set_parent(&bms);
  factory_reset.set_function(0x06);

  factory_reset.press_action();

  EXPECT_EQ(bms.queue_size(), 0);
}

}  // namespace esphome::daly_bms_ble::testing
