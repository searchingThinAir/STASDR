% stasdr miscellaneous control and configuration.
%
% This is a submodule of the stasdr object. It is not intended to be
% accessed directly, but through the top-level stasdr object.
%


%
% Copyright (c) 2018 Nuand LLC
%
% Permission is hereby granted, free of charge, to any person obtaining a copy
% of this software and associated documentation files (the "Software"), to deal
% in the Software without restriction, including without limitation the rights
% to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
% copies of the Software, and to permit persons to whom the Software is
% furnished to do so, subject to the following conditions:
%
% The above copyright notice and this permission notice shall be included in
% all copies or substantial portions of the Software.
%
% THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
% IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
% FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
% AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
% LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
% OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
% THE SOFTWARE.
%

% Modified by Searching Thin Air Ltd. on 2026-12-04 for the STA SDK. See NOTICE.
classdef stasdr_Misc < handle

    properties(SetAccess=immutable, Hidden=true)
        stasdr
    end

    properties(SetAccess=immutable)
        dc_power        % Read current power consumption
        dc_source       % Read DC power source
        temperature     % Read current temperature in 'C
    end

    properties(Dependent = true)
    end

    methods

        % Read the current device temperature
        function val = get.temperature(obj)
            val = single(0);
            tmp = single(0);
            [status, ~, val] = calllib('libstasdr', 'stasdr_get_rfic_temperature', obj.stasdr.device, tmp);
            stasdr.check_status('stasdr_get_rfic_temperature', status);
        end

        % Read the current DC power consumption
        function val = get.dc_power(obj)
            val = single(0);
            tmp = single(0);
            [status, ~, val] = calllib('libstasdr', 'stasdr_get_pmic_register', obj.stasdr.device, 'STASDR_PMIC_POWER', tmp);
            stasdr.check_status('stasdr_get_pmic_register', status);
        end

        % Read the DC power supply
        function val = get.dc_source(obj)
            source = int32(0);
            tmp = int32(0);
            [status, ~, source] = calllib('libstasdr', 'stasdr_get_power_source', obj.stasdr.device, tmp);
            stasdr.check_status('stasdr_get_power_source', status);
            switch source
                case 'STASDR_UNKNOWN'
                    val = 'UNKNOWN';
                case 'STASDR_PS_DC'
                    val = 'DC';
                case 'STASDR_PS_USB_VBUS'
                    val = 'USB';
                otherwise
                    val = 'UNKNOWN'
            end
        end

        % Construtor
        function obj = stasdr_Misc(dev)
            obj.stasdr = dev;
        end
    end
end
