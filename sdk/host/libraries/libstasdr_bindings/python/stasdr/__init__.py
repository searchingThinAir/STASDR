# Copyright (c) 2013-2018 Nuand LLC
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.


# Modified by Searching Thin Air Ltd. on 2026-12-04 for the STA SDK. See NOTICE.
__doc__ = """
CFFI-based Python 3 binding to libstasdr

Implements a Pythonic binding to libstasdr, the library for interfacing
with the STA-SDR module.

See help(stasdr.STASDR) for more information.

Basic usage:
>>> import stasdr
>>> b = stasdr.STASDR()
"""

from stasdr import _stasdr

STASDR = _stasdr.STASDR
from stasdr._stasdr import (STASDRError, Backend, ChannelLayout, ClockSelect, Correction,
                              DeviceSpeed, DevInfo, Direction, Format, GainMode, Loopback,
                              Range, RXMux, Version)

get_bootloader_list = _stasdr.get_bootloader_list
get_device_list = _stasdr.get_device_list
load_fw_from_bootloader = _stasdr.load_fw_from_bootloader
set_verbosity = _stasdr.set_verbosity
version = _stasdr.version

RX = _stasdr.RX
TX = _stasdr.TX
CHANNEL_RX = _stasdr.CHANNEL_RX
CHANNEL_TX = _stasdr.CHANNEL_TX


__all__ = ['STASDR', 'get_bootloader_list', 'get_device_list',
           'load_fw_from_bootloader', 'set_verbosity', 'version', 'RX', 'TX',
           'CHANNEL_RX', 'CHANNEL_TX', 'STASDRError', 'Backend', 'ChannelLayout',
           'ClockSelect', 'Correction', 'DeviceSpeed', 'DevInfo', 'Direction', 'Format',
           'GainMode', 'Loopback', 'Range', 'RXMux', 'Version']
