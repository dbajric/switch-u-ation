# Copyright 2026 Dinko Bajric
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

import esphome.codegen as cg
from esphome.components import switch, uart
import esphome.config_validation as cv

AUTO_LOAD = ["squared"]
DEPENDENCIES = ["uart"]

squared_ns = cg.esphome_ns.namespace("squared")
SquaredSwitch = squared_ns.class_(
    "SquaredSwitch", cg.Component, switch.Switch, uart.UARTDevice
)

CONFIG_SCHEMA = (
    switch.switch_schema(SquaredSwitch, block_inverted=True)
    .extend(uart.UART_DEVICE_SCHEMA)
    .extend(cv.COMPONENT_SCHEMA)
)


async def to_code(config):
    var = await switch.new_switch(config)
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)
