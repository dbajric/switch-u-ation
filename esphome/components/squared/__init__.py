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

"""Shared base for the Square D UART platforms (switch and light).

This component only carries the common C++ sources (frame reader, command
constants, checksum). It is auto-loaded by the `squared` switch and light
platforms and needs no configuration of its own.
"""

import esphome.codegen as cg
import esphome.config_validation as cv

squared_ns = cg.esphome_ns.namespace("squared")

CONFIG_SCHEMA = cv.Schema({})


async def to_code(config):
    pass
