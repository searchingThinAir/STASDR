% stasdr VCTCXO control and configuration.
%
% This is a submodule of the stasdr object. It is not intended to be
% accessed directly, but through the top-level stasdr object.
%


%
% Copyright (c) 2015 Nuand LLC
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
classdef stasdr_VCTCXO < handle

    properties(SetAccess=immutable, Hidden=true)
        stasdr
    end

    properties(SetAccess=immutable)
        stored_trim     % VCTCXO trim DAC value stored in flash
    end

    properties(Dependent = true)
        current_trim    % Currently applied VCTCXO trim DAC value. Changes to this value are immediately applied, but do not overwrite the value stored in flash.
    end

    methods
        % Write the current VCTCXO trim DAC value
        function obj = set.current_trim(obj, val)
            val_u16 = uint16(val);
            if val_u16 ~= val
                error('Provided VCTCXO Trim DAC value is outside allowed range.')
            end

            status = calllib('libstasdr', 'stasdr_dac_write', obj.stasdr.device, val_u16);
            stasdr.check_status('stasdr_dac_write', status);
        end

        % Read the current VCTCXO trim DAC value
        function curr = get.current_trim(obj)
            curr = uint16(0);
            [status, ~, curr] = calllib('libstasdr', 'stasdr_dac_read', obj.stasdr.device, curr);
            stasdr.check_status('stasdr_dac_read', status);
        end

        % Construtor
        function obj = stasdr_VCTCXO(dev)
            obj.stasdr = dev;

            % Fetch the VCTCXO trim stored in flash
            stored = uint16(0);
            [status, ~, stored] = calllib('libstasdr', 'stasdr_get_vctcxo_trim', obj.stasdr.device, stored);
            stasdr.check_status('stasdr_get_vctcxo_trim', status);

            obj.stored_trim = stored;
        end
    end
end
