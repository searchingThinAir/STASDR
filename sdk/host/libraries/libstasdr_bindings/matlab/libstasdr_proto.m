%
% Copyright (c) 2015-2018 Nuand LLC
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

% Background info:
% https://www.mathworks.com/help/matlab/matlab_external/passing-arguments-to-shared-library-functions.html#f44412
% https://ofekshilon.com/2016/07/15/on-matlabs-loadlibrary-proto-file-and-pcwin64-thunk/

% Modified by Searching Thin Air Ltd. on 2026-12-04 for the STA SDK. See NOTICE.
function [methodinfo,structs,enuminfo,ThunkLibName]=libstasdr_proto
%LIBSTASDR_PROTO Create structures to define interfaces found in libstasdr.

%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% Setup
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

ival={cell(1, 0)};
structs=[];
enuminfo=[];
fcnNum=1;
fcns=struct('name',         ival, ...
            'calltype',     ival, ...
            'LHS',          ival, ...
            'RHS',          ival, ...
            'alias',        ival, ...
            'thunkname',    ival);

arch = computer('arch');
switch arch
    case 'glnxa64'
        libname   = 'libstasdr_thunk_glnxa64';
        libsuffix = '.so';
        u64_type  = 'ulong';

    case 'win64'
        libname   = 'libstasdr_thunk_pcwin64';
        libsuffix = '.dll';
        u64_type  = 'uint64';

    case 'imac64'
        % Additional type changes for this may be required for OSX support
        libname   = 'libstasdr_thunk_imac64';
        libsuffix = '.dylib';
        u64_type  = 'ulong';

    otherwise
        error(['Unsupported architecture: ' arch]);
end

search_path = [ '.'; strsplit(path, pathsep)'];
for n = 1:length(search_path)
    to_check = fullfile(search_path{n}, [libname libsuffix]);
    if exist(to_check, 'file')
        %fprintf('Found %s\n', to_check);
        ThunkLibName = to_check;
        break
    else
        %fprintf('%s does not exist.\n', to_check);
    end
end

if ~exist('ThunkLibName', 'var')
    error(['Failed to find ' [libname libsuffix] '. Check path().']);
end

%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% Functions
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

% int stasdr_get_device_list ( struct stasdr_devinfo ** devices );
fcns.thunkname{fcnNum}='int32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_device_list'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdr_devinfoPtrPtr'};fcnNum=fcnNum+1;

% void stasdr_free_device_list ( struct stasdr_devinfo * devices );
fcns.thunkname{fcnNum}='voidvoidPtrThunk';fcns.name{fcnNum}='stasdr_free_device_list'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}=[]; fcns.RHS{fcnNum}={'stasdr_devinfoPtr'};fcnNum=fcnNum+1;

% void stasdr_init_devinfo ( struct stasdr_devinfo * info );
fcns.thunkname{fcnNum}='voidvoidPtrThunk';fcns.name{fcnNum}='stasdr_init_devinfo'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}=[]; fcns.RHS{fcnNum}={'stasdr_devinfoPtr'};fcnNum=fcnNum+1;

% int stasdr_get_devinfo ( struct stasdr * dev , struct stasdr_devinfo * info );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_devinfo'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_devinfoPtr'};fcnNum=fcnNum+1;

% int stasdr_get_devinfo_from_str ( const char * devstr , struct stasdr_devinfo * info );
fcns.thunkname{fcnNum}='int32cstringvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_devinfo_from_str'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'cstring', 'stasdr_devinfoPtr'};fcnNum=fcnNum+1;

% _Bool stasdr_devinfo_matches ( const struct stasdr_devinfo * a , const struct stasdr_devinfo * b );
fcns.thunkname{fcnNum}='_BoolvoidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_devinfo_matches'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='bool'; fcns.RHS{fcnNum}={'stasdr_devinfoPtr', 'stasdr_devinfoPtr'};fcnNum=fcnNum+1;

% _Bool stasdr_devstr_matches ( const char * dev_str , struct stasdr_devinfo * info );
fcns.thunkname{fcnNum}='_BoolcstringvoidPtrThunk';fcns.name{fcnNum}='stasdr_devstr_matches'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='bool'; fcns.RHS{fcnNum}={'cstring', 'stasdr_devinfoPtr'};fcnNum=fcnNum+1;

% int stasdr_open_with_devinfo ( struct stasdr ** device , struct stasdr_devinfo * devinfo );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_open_with_devinfo'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtrPtr', 'stasdr_devinfoPtr'};fcnNum=fcnNum+1;

% int stasdr_open ( struct stasdr ** device , const char * device_identifier );
fcns.thunkname{fcnNum}='int32voidPtrcstringThunk';fcns.name{fcnNum}='stasdr_open'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtrPtr', 'cstring'};fcnNum=fcnNum+1;

% void stasdr_close ( struct stasdr * device );
fcns.thunkname{fcnNum}='voidvoidPtrThunk';fcns.name{fcnNum}='stasdr_close'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}=[]; fcns.RHS{fcnNum}={'stasdrPtr'};fcnNum=fcnNum+1;

% void stasdr_set_usb_reset_on_open ( _Bool enabled );
fcns.thunkname{fcnNum}='void_BoolThunk';fcns.name{fcnNum}='stasdr_set_usb_reset_on_open'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}=[]; fcns.RHS{fcnNum}={'bool'};fcnNum=fcnNum+1;

% int stasdr_get_serial ( struct stasdr * dev , char * serial );
fcns.thunkname{fcnNum}='int32voidPtrcstringThunk';fcns.name{fcnNum}='stasdr_get_serial'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'cstring'};fcnNum=fcnNum+1;

% int stasdr_get_vctcxo_trim ( struct stasdr * dev , uint16_t * trim );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_vctcxo_trim'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint16Ptr'};fcnNum=fcnNum+1;

% int stasdr_get_fpga_size ( struct stasdr * dev , stasdr_fpga_size * size );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_fpga_size'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_fpga_sizePtr'};fcnNum=fcnNum+1;

% int stasdr_fw_version ( struct stasdr * dev , struct stasdr_version * version );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_fw_version'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_versionPtr'};fcnNum=fcnNum+1;

% int stasdr_is_fpga_configured ( struct stasdr * dev );
fcns.thunkname{fcnNum}='int32voidPtrThunk';fcns.name{fcnNum}='stasdr_is_fpga_configured'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr'};fcnNum=fcnNum+1;

% int stasdr_fpga_version ( struct stasdr * dev , struct stasdr_version * version );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_fpga_version'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_versionPtr'};fcnNum=fcnNum+1;

% stasdr_dev_speed stasdr_device_speed ( struct stasdr * dev );
fcns.thunkname{fcnNum}='stasdr_dev_speedvoidPtrThunk';fcns.name{fcnNum}='stasdr_device_speed'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='stasdr_dev_speed'; fcns.RHS{fcnNum}={'stasdrPtr'};fcnNum=fcnNum+1;

% int stasdr_enable_module ( struct stasdr * dev , stasdr_channel ch , _Bool enable );
fcns.thunkname{fcnNum}='int32voidPtrint32_BoolThunk';fcns.name{fcnNum}='stasdr_enable_module'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'bool'};fcnNum=fcnNum+1;

% int stasdr_set_txvga2 ( struct stasdr * dev , int gain );
fcns.thunkname{fcnNum}='int32voidPtrint32Thunk';fcns.name{fcnNum}='stasdr_set_txvga2'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'int32'};fcnNum=fcnNum+1;

% int stasdr_get_txvga2 ( struct stasdr * dev , int * gain );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_txvga2'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'int32Ptr'};fcnNum=fcnNum+1;

% int stasdr_set_txvga1 ( struct stasdr * dev , int gain );
fcns.thunkname{fcnNum}='int32voidPtrint32Thunk';fcns.name{fcnNum}='stasdr_set_txvga1'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'int32'};fcnNum=fcnNum+1;

% int stasdr_get_txvga1 ( struct stasdr * dev , int * gain );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_txvga1'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'int32Ptr'};fcnNum=fcnNum+1;

% int stasdr_set_lna_gain ( struct stasdr * dev , stasdr_lna_gain gain );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_lna_gainThunk';fcns.name{fcnNum}='stasdr_set_lna_gain'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_lna_gain'};fcnNum=fcnNum+1;

% int stasdr_get_lna_gain ( struct stasdr * dev , stasdr_lna_gain * gain );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_lna_gain'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_lna_gainPtr'};fcnNum=fcnNum+1;

% int stasdr_set_rxvga1 ( struct stasdr * dev , int gain );
fcns.thunkname{fcnNum}='int32voidPtrint32Thunk';fcns.name{fcnNum}='stasdr_set_rxvga1'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'int32'};fcnNum=fcnNum+1;

% int stasdr_get_rxvga1 ( struct stasdr * dev , int * gain );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_rxvga1'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'int32Ptr'};fcnNum=fcnNum+1;

% int stasdr_set_rxvga2 ( struct stasdr * dev , int gain );
fcns.thunkname{fcnNum}='int32voidPtrint32Thunk';fcns.name{fcnNum}='stasdr_set_rxvga2'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'int32'};fcnNum=fcnNum+1;

% int stasdr_get_rxvga2 ( struct stasdr * dev , int * gain );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_rxvga2'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'int32Ptr'};fcnNum=fcnNum+1;

% int stasdr_set_gain ( struct stasdr * dev , stasdr_channel ch , stasdr_gain gain );
fcns.thunkname{fcnNum}='int32voidPtrint32int32Thunk';fcns.name{fcnNum}='stasdr_set_gain'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'int32'};fcnNum=fcnNum+1;

% int stasdr_set_gain_mode ( struct stasdr * dev , stasdr_channel ch , stasdr_gain_mode mode );
fcns.thunkname{fcnNum}='int32voidPtrint32stasdr_gain_modeThunk';fcns.name{fcnNum}='stasdr_set_gain_mode'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_gain_mode'};fcnNum=fcnNum+1;

% int stasdr_get_gain_mode ( struct stasdr * dev , stasdr_channel ch , stasdr_gain_mode * mode );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_gain_mode'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_gain_modePtr'};fcnNum=fcnNum+1;

% int stasdr_set_sample_rate ( struct stasdr * dev , stasdr_channel ch , stasdr_sample_rate rate , stasdr_sample_rate * actual );
fcns.thunkname{fcnNum}='int32voidPtrint32uint32voidPtrThunk';fcns.name{fcnNum}='stasdr_set_sample_rate'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'uint32', 'uint32Ptr'};fcnNum=fcnNum+1;

% int stasdr_set_rational_sample_rate ( struct stasdr * dev , stasdr_channel ch , struct stasdr_rational_rate * rate , struct stasdr_rational_rate * actual );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_set_rational_sample_rate'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_rational_ratePtr', 'stasdr_rational_ratePtr'};fcnNum=fcnNum+1;

% int stasdr_get_sample_rate ( struct stasdr * dev , stasdr_channel ch , stasdr_sample_rate * rate );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_sample_rate'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'uint32Ptr'};fcnNum=fcnNum+1;

% int stasdr_get_rational_sample_rate ( struct stasdr * dev , stasdr_channel ch , struct stasdr_rational_rate * rate );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_rational_sample_rate'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_rational_ratePtr'};fcnNum=fcnNum+1;

% int stasdr_set_sampling ( struct stasdr * dev , stasdr_sampling sampling );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_samplingThunk';fcns.name{fcnNum}='stasdr_set_sampling'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_sampling'};fcnNum=fcnNum+1;

% int stasdr_set_rx_mux ( struct stasdr * dev , stasdr_rx_mux mux );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_rx_muxThunk';fcns.name{fcnNum}='stasdr_set_rx_mux'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_rx_mux'};fcnNum=fcnNum+1;

% int stasdr_get_rx_mux ( struct stasdr * dev , stasdr_rx_mux * mode );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_rx_mux'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_rx_muxPtr'};fcnNum=fcnNum+1;

% int stasdr_get_sampling ( struct stasdr * dev , stasdr_sampling * sampling );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_sampling'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_samplingPtr'};fcnNum=fcnNum+1;

% int stasdr_set_bandwidth ( struct stasdr * dev , stasdr_channel ch , stasdr_bandwidth bandwidth , stasdr_bandwidth * actual );
fcns.thunkname{fcnNum}='int32voidPtrint32uint32voidPtrThunk';fcns.name{fcnNum}='stasdr_set_bandwidth'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'uint32', 'uint32Ptr'};fcnNum=fcnNum+1;

% int stasdr_get_bandwidth ( struct stasdr * dev , stasdr_channel ch , stasdr_bandwidth * bandwidth );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_bandwidth'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'uint32Ptr'};fcnNum=fcnNum+1;

% int stasdr_set_lpf_mode ( struct stasdr * dev , stasdr_channel ch , stasdr_lpf_mode mode );
fcns.thunkname{fcnNum}='int32voidPtrint32stasdr_lpf_modeThunk';fcns.name{fcnNum}='stasdr_set_lpf_mode'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_lpf_mode'};fcnNum=fcnNum+1;

% int stasdr_get_lpf_mode ( struct stasdr * dev , stasdr_channel ch , stasdr_lpf_mode * mode );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_lpf_mode'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_lpf_modePtr'};fcnNum=fcnNum+1;

% int stasdr_select_band ( struct stasdr * dev , stasdr_channel ch , stasdr_frequency frequency );
fcns.thunkname{fcnNum}=['int32voidPtrint32' u64_type 'Thunk'];fcns.name{fcnNum}='stasdr_select_band'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', u64_type};fcnNum=fcnNum+1;

% int stasdr_set_frequency ( struct stasdr * dev , stasdr_channel ch , stasdr_frequency frequency );
fcns.thunkname{fcnNum}=['int32voidPtrint32' u64_type 'Thunk'];fcns.name{fcnNum}='stasdr_set_frequency'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', u64_type};fcnNum=fcnNum+1;

% int stasdr_schedule_retune ( struct stasdr * dev , stasdr_channel ch , stasdr_timestamp timestamp , stasdr_frequency frequency , struct stasdr_quick_tune * quick_tune );
fcns.thunkname{fcnNum}=['int32voidPtrint32' u64_type u64_type 'voidPtrThunk'];fcns.name{fcnNum}='stasdr_schedule_retune'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', u64_type, u64_type, 'voidPtr'};fcnNum=fcnNum+1;

% int stasdr_cancel_scheduled_retunes ( struct stasdr * dev , stasdr_channel ch );
fcns.thunkname{fcnNum}='int32voidPtrint32Thunk';fcns.name{fcnNum}='stasdr_cancel_scheduled_retunes'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel'};fcnNum=fcnNum+1;

% int stasdr_get_frequency ( struct stasdr * dev , stasdr_channel ch , stasdr_frequency * frequency );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_frequency'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', [u64_type 'Ptr'] };fcnNum=fcnNum+1;

% int stasdr_get_quick_tune ( struct stasdr * dev , stasdr_channel ch , struct stasdr_quick_tune * quick_tune );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_quick_tune'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'voidPtr'};fcnNum=fcnNum+1;

% int stasdr_set_tuning_mode ( struct stasdr * dev , stasdr_tuning_mode mode );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_tuning_modeThunk';fcns.name{fcnNum}='stasdr_set_tuning_mode'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_tuning_mode'};fcnNum=fcnNum+1;

% int stasdr_set_loopback ( struct stasdr * dev , stasdr_loopback lb );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_loopbackThunk';fcns.name{fcnNum}='stasdr_set_loopback'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_loopback'};fcnNum=fcnNum+1;

% int stasdr_get_loopback ( struct stasdr * dev , stasdr_loopback * lb );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_loopback'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_loopbackPtr'};fcnNum=fcnNum+1;

% int stasdr_set_smb_mode ( struct stasdr * dev , stasdr_smb_mode mode );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_smb_modeThunk';fcns.name{fcnNum}='stasdr_set_smb_mode'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_smb_mode'};fcnNum=fcnNum+1;

% int stasdr_get_smb_mode ( struct stasdr * dev , stasdr_smb_mode * mode );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_smb_mode'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_smb_modePtr'};fcnNum=fcnNum+1;

% int stasdr_set_rational_smb_frequency ( struct stasdr * dev , struct stasdr_rational_rate * rate , struct stasdr_rational_rate * actual );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_set_rational_smb_frequency'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_rational_ratePtr', 'stasdr_rational_ratePtr'};fcnNum=fcnNum+1;

% int stasdr_set_smb_frequency ( struct stasdr * dev , uint32_t rate , uint32_t * actual );
fcns.thunkname{fcnNum}='int32voidPtruint32voidPtrThunk';fcns.name{fcnNum}='stasdr_set_smb_frequency'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint32', 'uint32Ptr'};fcnNum=fcnNum+1;

% int stasdr_get_rational_smb_frequency ( struct stasdr * dev , struct stasdr_rational_rate * rate );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_rational_smb_frequency'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_rational_ratePtr'};fcnNum=fcnNum+1;

% int stasdr_get_smb_frequency ( struct stasdr * dev , unsigned int * rate );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_smb_frequency'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint32Ptr'};fcnNum=fcnNum+1;

% int stasdr_trigger_init ( struct stasdr * dev , stasdr_channel ch , stasdr_trigger_signal signal , struct stasdr_trigger * trigger );
fcns.thunkname{fcnNum}='int32voidPtrint32stasdr_trigger_signalvoidPtrThunk';fcns.name{fcnNum}='stasdr_trigger_init'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_trigger_signal', 'stasdr_triggerPtr'};fcnNum=fcnNum+1;

% int stasdr_trigger_arm ( struct stasdr * dev , const struct stasdr_trigger * trigger , _Bool arm , uint64_t resv1 , uint64_t resv2 );
fcns.thunkname{fcnNum}=['int32voidPtrvoidPtr_Bool' u64_type u64_type 'Thunk'];fcns.name{fcnNum}='stasdr_trigger_arm'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_triggerPtr', 'bool', u64_type, u64_type};fcnNum=fcnNum+1;

% int stasdr_trigger_fire ( struct stasdr * dev , const struct stasdr_trigger * trigger );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_trigger_fire'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_triggerPtr'};fcnNum=fcnNum+1;

% int stasdr_trigger_state ( struct stasdr * dev , const struct stasdr_trigger * trigger , _Bool * is_armed , _Bool * has_fired , _Bool * fire_requested , uint64_t * resv1 , uint64_t * resv2 );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrvoidPtrvoidPtrvoidPtrvoidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_trigger_state'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_triggerPtr', 'boolPtr', 'boolPtr', 'boolPtr', [u64_type 'Ptr'], [u64_type 'Ptr']};fcnNum=fcnNum+1;

% int stasdr_set_correction ( struct stasdr * dev , stasdr_channel ch , stasdr_correction corr , stasdr_correction_value value );
fcns.thunkname{fcnNum}='int32voidPtrint32stasdr_correctionint16Thunk';fcns.name{fcnNum}='stasdr_set_correction'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_correction', 'int16'};fcnNum=fcnNum+1;

% int stasdr_get_correction ( struct stasdr * dev , stasdr_channel ch , stasdr_correction corr , stasdr_correction_value * value );
fcns.thunkname{fcnNum}='int32voidPtrint32stasdr_correctionvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_correction'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_correction', 'int16Ptr'};fcnNum=fcnNum+1;

% int stasdr_set_vctcxo_tamer_mode ( struct stasdr * dev , stasdr_vctcxo_tamer_mode mode );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_vctcxo_tamer_modeThunk';fcns.name{fcnNum}='stasdr_set_vctcxo_tamer_mode'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_vctcxo_tamer_mode'};fcnNum=fcnNum+1;

% int stasdr_get_vctcxo_tamer_mode ( struct stasdr * dev , stasdr_vctcxo_tamer_mode * mode );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_vctcxo_tamer_mode'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_vctcxo_tamer_modePtr'};fcnNum=fcnNum+1;

% int stasdr_dac_write ( struct stasdr * dev , uint16_t val );
fcns.thunkname{fcnNum}='int32voidPtruint16Thunk';fcns.name{fcnNum}='stasdr_dac_write'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint16'};fcnNum=fcnNum+1;

% int stasdr_dac_read ( struct stasdr * dev , uint16_t * val );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_dac_read'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint16Ptr'};fcnNum=fcnNum+1;

% int stasdr_expansion_attach ( struct stasdr * dev , stasdr_xb xb );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_xbThunk';fcns.name{fcnNum}='stasdr_expansion_attach'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_xb'};fcnNum=fcnNum+1;

% int stasdr_expansion_get_attached ( struct stasdr * dev , stasdr_xb * xb );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_expansion_get_attached'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_xbPtr'};fcnNum=fcnNum+1;

% int stasdr_xb200_set_filterbank ( struct stasdr * dev , stasdr_channel ch , stasdr_xb200_filter filter );
fcns.thunkname{fcnNum}='int32voidPtrint32stasdr_xb200_filterThunk';fcns.name{fcnNum}='stasdr_xb200_set_filterbank'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_xb200_filter'};fcnNum=fcnNum+1;

% int stasdr_xb200_get_filterbank ( struct stasdr * dev , stasdr_channel ch , stasdr_xb200_filter * filter );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_xb200_get_filterbank'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_xb200_filterPtr'};fcnNum=fcnNum+1;

% int stasdr_xb200_set_path ( struct stasdr * dev , stasdr_channel ch , stasdr_xb200_path path );
fcns.thunkname{fcnNum}='int32voidPtrint32stasdr_xb200_pathThunk';fcns.name{fcnNum}='stasdr_xb200_set_path'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_xb200_path'};fcnNum=fcnNum+1;

% int stasdr_xb200_get_path ( struct stasdr * dev , stasdr_channel ch , stasdr_xb200_path * path );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_xb200_get_path'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_xb200_pathPtr'};fcnNum=fcnNum+1;

% int stasdr_xb300_set_trx ( struct stasdr * dev , stasdr_xb300_trx trx );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_xb300_trxThunk';fcns.name{fcnNum}='stasdr_xb300_set_trx'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_xb300_trx'};fcnNum=fcnNum+1;

% int stasdr_xb300_get_trx ( struct stasdr * dev , stasdr_xb300_trx * trx );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_xb300_get_trx'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_xb300_trxPtr'};fcnNum=fcnNum+1;

% int stasdr_xb300_set_amplifier_enable ( struct stasdr * dev , stasdr_xb300_amplifier amp , _Bool enable );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_xb300_amplifier_BoolThunk';fcns.name{fcnNum}='stasdr_xb300_set_amplifier_enable'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_xb300_amplifier', 'bool'};fcnNum=fcnNum+1;

% int stasdr_xb300_get_amplifier_enable ( struct stasdr * dev , stasdr_xb300_amplifier amp , _Bool * enable );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_xb300_amplifiervoidPtrThunk';fcns.name{fcnNum}='stasdr_xb300_get_amplifier_enable'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_xb300_amplifier', 'boolPtr'};fcnNum=fcnNum+1;

% int stasdr_xb300_get_output_power ( struct stasdr * dev , float * val );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_xb300_get_output_power'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'singlePtr'};fcnNum=fcnNum+1;

% int stasdr_expansion_gpio_read ( struct stasdr * dev , uint32_t * val );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_expansion_gpio_read'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint32Ptr'};fcnNum=fcnNum+1;

% int stasdr_expansion_gpio_write ( struct stasdr * dev , uint32_t val );
fcns.thunkname{fcnNum}='int32voidPtruint32Thunk';fcns.name{fcnNum}='stasdr_expansion_gpio_write'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint32'};fcnNum=fcnNum+1;

% int stasdr_expansion_gpio_masked_write ( struct stasdr * dev , uint32_t mask , uint32_t value );
fcns.thunkname{fcnNum}='int32voidPtruint32uint32Thunk';fcns.name{fcnNum}='stasdr_expansion_gpio_masked_write'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint32', 'uint32'};fcnNum=fcnNum+1;

% int stasdr_expansion_gpio_dir_read ( struct stasdr * dev , uint32_t * outputs );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_expansion_gpio_dir_read'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint32Ptr'};fcnNum=fcnNum+1;

% int stasdr_expansion_gpio_dir_write ( struct stasdr * dev , uint32_t outputs );
fcns.thunkname{fcnNum}='int32voidPtruint32Thunk';fcns.name{fcnNum}='stasdr_expansion_gpio_dir_write'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint32'};fcnNum=fcnNum+1;

% int stasdr_expansion_gpio_dir_masked_write ( struct stasdr * dev , uint32_t mask , uint32_t outputs );
fcns.thunkname{fcnNum}='int32voidPtruint32uint32Thunk';fcns.name{fcnNum}='stasdr_expansion_gpio_dir_masked_write'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint32', 'uint32'};fcnNum=fcnNum+1;

% const char * stasdr_backend_str ( stasdr_backend backend );
fcns.thunkname{fcnNum}='cstringstasdr_backendThunk';fcns.name{fcnNum}='stasdr_backend_str'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='cstring'; fcns.RHS{fcnNum}={'stasdr_backend'};fcnNum=fcnNum+1;

% void stasdr_version ( struct stasdr_version * version );
fcns.thunkname{fcnNum}='voidvoidPtrThunk';fcns.name{fcnNum}='stasdr_version'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}=[]; fcns.RHS{fcnNum}={'stasdr_versionPtr'};fcnNum=fcnNum+1;

% void stasdr_log_set_verbosity ( stasdr_log_level level );
fcns.thunkname{fcnNum}='voidstasdr_log_levelThunk';fcns.name{fcnNum}='stasdr_log_set_verbosity'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}=[]; fcns.RHS{fcnNum}={'stasdr_log_level'};fcnNum=fcnNum+1;

% int stasdr_get_fw_log ( struct stasdr * dev , const char * filename );
fcns.thunkname{fcnNum}='int32voidPtrcstringThunk';fcns.name{fcnNum}='stasdr_get_fw_log'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'cstring'};fcnNum=fcnNum+1;

% int stasdr_get_timestamp ( struct stasdr * dev , stasdr_direction dir , stasdr_timestamp * timestamp );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_directionvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_timestamp'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_direction', [u64_type 'Ptr']};fcnNum=fcnNum+1;

% int stasdr_init_stream ( struct stasdr_stream ** stream , struct stasdr * dev , stasdr_stream_cb callback , void *** buffers , size_t num_buffers , stasdr_format format , size_t samples_per_buffer , size_t num_transfers , void * user_data );
% NOTE: Matlab does not support FcnPtr or voidPtrPtrPtr (last checked: R2017b)
%fcns.thunkname{fcnNum}=['int32voidPtrvoidPtrvoidPtrvoidPtr' u64_type 'stasdr_format' u64_type u64_type 'voidPtrThunk'];fcns.name{fcnNum}='stasdr_init_stream'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdr_streamPtrPtr', 'stasdrPtr', 'FcnPtr', 'voidPtrPtrPtr', u64_type, 'stasdr_format', u64_type, u64_type, 'voidPtr'};fcnNum=fcnNum+1;

% int stasdr_stream ( struct stasdr_stream * stream , stasdr_channel_layout layout );
% NOTE: cannot stasdr_init_stream, so this function is unusable
%fcns.thunkname{fcnNum}='int32voidPtrstasdr_channel_layoutThunk';fcns.name{fcnNum}='stasdr_stream'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdr_streamPtr', 'stasdr_channel'};fcnNum=fcnNum+1;

% int stasdr_submit_stream_buffer ( struct stasdr_stream * stream , void * buffer , unsigned int timeout_ms );
% NOTE: cannot stasdr_init_stream, so this function is unusable
%fcns.thunkname{fcnNum}='int32voidPtrvoidPtruint32Thunk';fcns.name{fcnNum}='stasdr_submit_stream_buffer'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdr_streamPtr', 'voidPtr', 'uint32'};fcnNum=fcnNum+1;

% int stasdr_submit_stream_buffer_nb ( struct stasdr_stream * stream , void * buffer );
% NOTE: cannot stasdr_init_stream, so this function is unusable
%fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_submit_stream_buffer_nb'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdr_streamPtr', 'voidPtr'};fcnNum=fcnNum+1;

% void stasdr_deinit_stream ( struct stasdr_stream * stream );
% NOTE: cannot stasdr_init_stream, so this function is unusable
%fcns.thunkname{fcnNum}='voidvoidPtrThunk';fcns.name{fcnNum}='stasdr_deinit_stream'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}=[]; fcns.RHS{fcnNum}={'stasdr_streamPtr'};fcnNum=fcnNum+1;

% int stasdr_set_stream_timeout ( struct stasdr * dev , stasdr_direction dir , unsigned int timeout );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_directionuint32Thunk';fcns.name{fcnNum}='stasdr_set_stream_timeout'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_direction', 'uint32'};fcnNum=fcnNum+1;

% int stasdr_get_stream_timeout ( struct stasdr * dev , stasdr_direction dir , unsigned int * timeout );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_directionvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_stream_timeout'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_direction', 'uint32Ptr'};fcnNum=fcnNum+1;

% int stasdr_sync_config ( struct stasdr * dev , stasdr_channel_layout layout , stasdr_format format , unsigned int num_buffers , unsigned int buffer_size , unsigned int num_transfers , unsigned int stream_timeout );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_channel_layoutstasdr_formatuint32uint32uint32uint32Thunk';fcns.name{fcnNum}='stasdr_sync_config'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_format', 'uint32', 'uint32', 'uint32', 'uint32'};fcnNum=fcnNum+1;

% int stasdr_sync_tx ( struct stasdr * dev , const void * samples , unsigned int num_samples , struct stasdr_metadata * metadata , unsigned int timeout_ms );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtruint32voidPtruint32Thunk';fcns.name{fcnNum}='stasdr_sync_tx'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'voidPtr', 'uint32', 'stasdr_metadataPtr', 'uint32'};fcnNum=fcnNum+1;

% int stasdr_sync_rx ( struct stasdr * dev , void * samples , unsigned int num_samples , struct stasdr_metadata * metadata , unsigned int timeout_ms );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtruint32voidPtruint32Thunk';fcns.name{fcnNum}='stasdr_sync_rx'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'voidPtr', 'uint32', 'stasdr_metadataPtr', 'uint32'};fcnNum=fcnNum+1;

% int stasdr_flash_firmware ( struct stasdr * dev , const char * firmware );
fcns.thunkname{fcnNum}='int32voidPtrcstringThunk';fcns.name{fcnNum}='stasdr_flash_firmware'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'cstring'};fcnNum=fcnNum+1;

% int stasdr_load_fpga ( struct stasdr * dev , const char * fpga );
fcns.thunkname{fcnNum}='int32voidPtrcstringThunk';fcns.name{fcnNum}='stasdr_load_fpga'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'cstring'};fcnNum=fcnNum+1;

% int stasdr_flash_fpga ( struct stasdr * dev , const char * fpga_image );
fcns.thunkname{fcnNum}='int32voidPtrcstringThunk';fcns.name{fcnNum}='stasdr_flash_fpga'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'cstring'};fcnNum=fcnNum+1;

% int stasdr_erase_stored_fpga ( struct stasdr * dev );
fcns.thunkname{fcnNum}='int32voidPtrThunk';fcns.name{fcnNum}='stasdr_erase_stored_fpga'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr'};fcnNum=fcnNum+1;

% int stasdr_device_reset ( struct stasdr * dev );
fcns.thunkname{fcnNum}='int32voidPtrThunk';fcns.name{fcnNum}='stasdr_device_reset'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr'};fcnNum=fcnNum+1;

% int stasdr_jump_to_bootloader ( struct stasdr * dev );
fcns.thunkname{fcnNum}='int32voidPtrThunk';fcns.name{fcnNum}='stasdr_jump_to_bootloader'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr'};fcnNum=fcnNum+1;

% int stasdr_get_bootloader_list ( struct stasdr_devinfo ** list );
fcns.thunkname{fcnNum}='int32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_bootloader_list'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdr_devinfoPtrPtr'};fcnNum=fcnNum+1;

% int stasdr_load_fw_from_bootloader ( const char * device_identifier , stasdr_backend backend , uint8_t bus , uint8_t addr , const char * file );
fcns.thunkname{fcnNum}='int32cstringstasdr_backenduint8uint8cstringThunk';fcns.name{fcnNum}='stasdr_load_fw_from_bootloader'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'cstring', 'stasdr_backend', 'uint8', 'uint8', 'cstring'};fcnNum=fcnNum+1;

% struct stasdr_image * stasdr_alloc_image ( struct stasdr * dev , stasdr_image_type type , uint32_t address , uint32_t length );
fcns.thunkname{fcnNum}='voidPtrvoidPtrstasdr_image_typeuint32uint32Thunk';fcns.name{fcnNum}='stasdr_alloc_image'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='stasdr_imagePtr'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_image_type', 'uint32', 'uint32'};fcnNum=fcnNum+1;

% struct stasdr_image * stasdr_alloc_cal_image ( struct stasdr * dev , stasdr_fpga_size fpga_size , uint16_t vctcxo_trim );
fcns.thunkname{fcnNum}='voidPtrvoidPtrstasdr_fpga_sizeuint16Thunk';fcns.name{fcnNum}='stasdr_alloc_cal_image'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='stasdr_imagePtr'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_fpga_size', 'uint16'};fcnNum=fcnNum+1;

% void stasdr_free_image ( struct stasdr_image * image );
fcns.thunkname{fcnNum}='voidvoidPtrThunk';fcns.name{fcnNum}='stasdr_free_image'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}=[]; fcns.RHS{fcnNum}={'stasdr_imagePtr'};fcnNum=fcnNum+1;

% int stasdr_image_write ( struct stasdr * dev , struct stasdr_image * image , const char * file );
fcns.thunkname{fcnNum}='int32voidPtrcstringThunk';fcns.name{fcnNum}='stasdr_image_write'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_imagePtr', 'cstring'};fcnNum=fcnNum+1;

% int stasdr_image_read ( struct stasdr_image * image , const char * file );
fcns.thunkname{fcnNum}='int32voidPtrcstringThunk';fcns.name{fcnNum}='stasdr_image_read'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdr_imagePtr', 'cstring'};fcnNum=fcnNum+1;

% int stasdr_si5338_read ( struct stasdr * dev , uint8_t address , uint8_t * val );
fcns.thunkname{fcnNum}='int32voidPtruint8voidPtrThunk';fcns.name{fcnNum}='stasdr_si5338_read'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint8', 'uint8Ptr'};fcnNum=fcnNum+1;

% int stasdr_si5338_write ( struct stasdr * dev , uint8_t address , uint8_t val );
fcns.thunkname{fcnNum}='int32voidPtruint8uint8Thunk';fcns.name{fcnNum}='stasdr_si5338_write'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint8', 'uint8'};fcnNum=fcnNum+1;

% int stasdr_lms_read ( struct stasdr * dev , uint8_t address , uint8_t * val );
fcns.thunkname{fcnNum}='int32voidPtruint8voidPtrThunk';fcns.name{fcnNum}='stasdr_lms_read'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint8', 'uint8Ptr'};fcnNum=fcnNum+1;

% int stasdr_lms_write ( struct stasdr * dev , uint8_t address , uint8_t val );
fcns.thunkname{fcnNum}='int32voidPtruint8uint8Thunk';fcns.name{fcnNum}='stasdr_lms_write'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint8', 'uint8'};fcnNum=fcnNum+1;

% int stasdr_lms_set_dc_cals ( struct stasdr * dev , const struct stasdr_lms_dc_cals * dc_cals );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_lms_set_dc_cals'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_lms_dc_calsPtr'};fcnNum=fcnNum+1;

% int stasdr_lms_get_dc_cals ( struct stasdr * dev , struct stasdr_lms_dc_cals * dc_cals );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_lms_get_dc_cals'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_lms_dc_calsPtr'};fcnNum=fcnNum+1;

% int stasdr_config_gpio_read ( struct stasdr * dev , uint32_t * val );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_config_gpio_read'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint32Ptr'};fcnNum=fcnNum+1;

% int stasdr_config_gpio_write ( struct stasdr * dev , uint32_t val );
fcns.thunkname{fcnNum}='int32voidPtruint32Thunk';fcns.name{fcnNum}='stasdr_config_gpio_write'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint32'};fcnNum=fcnNum+1;

% int stasdr_xb_spi_write ( struct stasdr * dev , uint32_t val );
fcns.thunkname{fcnNum}='int32voidPtruint32Thunk';fcns.name{fcnNum}='stasdr_xb_spi_write'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint32'};fcnNum=fcnNum+1;

% int stasdr_calibrate_dc ( struct stasdr * dev , stasdr_cal_module module );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_cal_moduleThunk';fcns.name{fcnNum}='stasdr_calibrate_dc'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_cal_module'};fcnNum=fcnNum+1;

% int stasdr_read_trigger ( struct stasdr * dev , stasdr_channel ch , stasdr_trigger_signal signal , uint8_t * val );
fcns.thunkname{fcnNum}='int32voidPtrint32stasdr_trigger_signalvoidPtrThunk';fcns.name{fcnNum}='stasdr_read_trigger'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_trigger_signal', 'uint8Ptr'};fcnNum=fcnNum+1;

% int stasdr_write_trigger ( struct stasdr * dev , stasdr_channel ch , stasdr_trigger_signal signal , uint8_t val );
fcns.thunkname{fcnNum}='int32voidPtrint32stasdr_trigger_signaluint8Thunk';fcns.name{fcnNum}='stasdr_write_trigger'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_trigger_signal', 'uint8'};fcnNum=fcnNum+1;

% int stasdr_erase_flash ( struct stasdr * dev , uint32_t erase_block , uint32_t count );
fcns.thunkname{fcnNum}='int32voidPtruint32uint32Thunk';fcns.name{fcnNum}='stasdr_erase_flash'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint32', 'uint32'};fcnNum=fcnNum+1;

% int stasdr_read_flash ( struct stasdr * dev , uint8_t * buf , uint32_t page , uint32_t count );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtruint32uint32Thunk';fcns.name{fcnNum}='stasdr_read_flash'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint8Ptr', 'uint32', 'uint32'};fcnNum=fcnNum+1;

% int stasdr_write_flash ( struct stasdr * dev , const uint8_t * buf , uint32_t page , uint32_t count );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtruint32uint32Thunk';fcns.name{fcnNum}='stasdr_write_flash'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint8Ptr', 'uint32', 'uint32'};fcnNum=fcnNum+1;

% const char * stasdr_strerror ( int error );
fcns.thunkname{fcnNum}='cstringint32Thunk';fcns.name{fcnNum}='stasdr_strerror'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='cstring'; fcns.RHS{fcnNum}={'int32'};fcnNum=fcnNum+1;

% const char * stasdr_get_board_name ( struct stasdr * dev );
fcns.thunkname{fcnNum}='cstringvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_board_name'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='cstring'; fcns.RHS{fcnNum}={'stasdrPtr'};fcnNum=fcnNum+1;

% size_t stasdr_get_channel_count ( struct stasdr * dev , stasdr_direction dir );
fcns.thunkname{fcnNum}=[ u64_type 'voidPtrstasdr_directionThunk'];fcns.name{fcnNum}='stasdr_get_channel_count'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}=u64_type; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_direction'};fcnNum=fcnNum+1;

% int stasdr_get_gain ( struct stasdr * dev , stasdr_channel ch , stasdr_gain * gain );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_gain'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'int32Ptr'};fcnNum=fcnNum+1;

% int stasdr_get_gain_modes ( struct stasdr * dev , stasdr_channel ch , const struct stasdr_gain_modes ** modes );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_gain_modes'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_gain_modesPtrPtr'};fcnNum=fcnNum+1;

% int stasdr_get_gain_range ( struct stasdr * dev , stasdr_channel ch , const struct stasdr_range ** range );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_gain_range'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_rangePtrPtr'};fcnNum=fcnNum+1;

% int stasdr_set_gain_stage ( struct stasdr * dev , stasdr_channel ch , const char * stage , stasdr_gain gain );
fcns.thunkname{fcnNum}='int32voidPtrint32cstringint32Thunk';fcns.name{fcnNum}='stasdr_set_gain_stage'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'cstring', 'int32'};fcnNum=fcnNum+1;

% int stasdr_get_gain_stage ( struct stasdr * dev , stasdr_channel ch , const char * stage , stasdr_gain * gain );
fcns.thunkname{fcnNum}='int32voidPtrint32cstringvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_gain_stage'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'cstring', 'int32Ptr'};fcnNum=fcnNum+1;

% int stasdr_get_gain_stage_range ( struct stasdr * dev , stasdr_channel ch , const char * stage , const struct stasdr_range ** range );
fcns.thunkname{fcnNum}='int32voidPtrint32cstringvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_gain_stage_range'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'cstring', 'stasdr_rangePtrPtr'};fcnNum=fcnNum+1;

% int stasdr_get_gain_stages ( struct stasdr * dev , stasdr_channel ch , const char ** stages , size_t count );
fcns.thunkname{fcnNum}=['int32voidPtrint32voidPtr' u64_type 'Thunk'];fcns.name{fcnNum}='stasdr_get_gain_stages'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stringPtrPtr', u64_type};fcnNum=fcnNum+1;

% int stasdr_get_sample_rate_range ( struct stasdr * dev , stasdr_channel ch , const struct stasdr_range ** range );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_sample_rate_range'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_rangePtrPtr'};fcnNum=fcnNum+1;

% int stasdr_get_bandwidth_range ( struct stasdr * dev , stasdr_channel ch , const struct stasdr_range ** range );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_bandwidth_range'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_rangePtrPtr'};fcnNum=fcnNum+1;

% int stasdr_get_frequency_range ( struct stasdr * dev , stasdr_channel ch , const struct stasdr_range ** range );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_frequency_range'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stasdr_rangePtrPtr'};fcnNum=fcnNum+1;

% int stasdr_set_rf_port ( struct stasdr * dev , stasdr_channel ch , const char * port );
fcns.thunkname{fcnNum}='int32voidPtrint32cstringThunk';fcns.name{fcnNum}='stasdr_set_rf_port'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'cstring'};fcnNum=fcnNum+1;

% int stasdr_get_rf_port ( struct stasdr * dev , stasdr_channel ch , const char ** port );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_rf_port'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stringPtrPtr'};fcnNum=fcnNum+1;

% int stasdr_get_rf_ports ( struct stasdr * dev , stasdr_channel ch , const char ** ports , unsigned int count );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtruint32Thunk';fcns.name{fcnNum}='stasdr_get_rf_ports'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'stringPtrPtr', 'uint32'};fcnNum=fcnNum+1;

% int stasdr_get_loopback_modes ( struct stasdr * dev , const struct stasdr_loopback_modes ** modes );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_loopback_modes'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_loopback_modesPtrPtr'};fcnNum=fcnNum+1;

%  _Bool stasdr_is_loopback_mode_supported ( struct stasdr * dev , stasdr_loopback mode );
fcns.thunkname{fcnNum}='_BoolvoidPtrstasdr_loopbackThunk';fcns.name{fcnNum}='stasdr_is_loopback_mode_supported'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='bool'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_loopback'};fcnNum=fcnNum+1;

% int stasdr_interleave_stream_buffer ( stasdr_channel_layout layout , stasdr_format format , unsigned int buffer_size , void * samples );
fcns.thunkname{fcnNum}='int32stasdr_channel_layoutstasdr_formatuint32voidPtrThunk';fcns.name{fcnNum}='stasdr_interleave_stream_buffer'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdr_channel', 'stasdr_format', 'uint32', 'voidPtr'};fcnNum=fcnNum+1;

% int stasdr_deinterleave_stream_buffer ( stasdr_channel_layout layout , stasdr_format format , unsigned int buffer_size , void * samples );
fcns.thunkname{fcnNum}='int32stasdr_channel_layoutstasdr_formatuint32voidPtrThunk';fcns.name{fcnNum}='stasdr_deinterleave_stream_buffer'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdr_channel', 'stasdr_format', 'uint32', 'voidPtr'};fcnNum=fcnNum+1;

% int stasdr_trim_dac_write ( struct stasdr * dev , uint16_t val );
fcns.thunkname{fcnNum}='int32voidPtruint16Thunk';fcns.name{fcnNum}='stasdr_trim_dac_write'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint16'};fcnNum=fcnNum+1;

% int stasdr_trim_dac_read ( struct stasdr * dev , uint16_t * val );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_trim_dac_read'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint16Ptr'};fcnNum=fcnNum+1;

% int stasdr_get_tuning_mode ( struct stasdr * dev , stasdr_tuning_mode * mode );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_tuning_mode'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_tuning_modePtr'};fcnNum=fcnNum+1;

% int stasdr_get_bias_tee ( struct stasdr * dev , stasdr_channel ch , _Bool * enable );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrThunk';fcns.name{fcnNum}='stasdr_get_bias_tee'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'boolPtr'};fcnNum=fcnNum+1;

% int stasdr_set_bias_tee ( struct stasdr * dev , stasdr_channel ch , _Bool enable );
fcns.thunkname{fcnNum}='int32voidPtrint32_BoolThunk';fcns.name{fcnNum}='stasdr_set_bias_tee'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'bool'};fcnNum=fcnNum+1;

% int stasdr_get_rfic_register ( struct stasdr * dev , uint16_t address , uint8_t * val );
fcns.thunkname{fcnNum}='int32voidPtruint16voidPtrThunk';fcns.name{fcnNum}='stasdr_get_rfic_register'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint16', 'uint8Ptr'};fcnNum=fcnNum+1;

% int stasdr_set_rfic_register ( struct stasdr * dev , uint16_t address , uint8_t val );
fcns.thunkname{fcnNum}='int32voidPtruint16uint8Thunk';fcns.name{fcnNum}='stasdr_set_rfic_register'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint16', 'uint8'};fcnNum=fcnNum+1;

% int stasdr_get_rfic_temperature ( struct stasdr * dev , float * val );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_rfic_temperature'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'singlePtr'};fcnNum=fcnNum+1;

% int stasdr_get_rfic_rssi ( struct stasdr * dev , stasdr_channel ch , int32_t * pre_rssi , int32_t * sym_rssi );
fcns.thunkname{fcnNum}='int32voidPtrint32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_rfic_rssi'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_channel', 'int32Ptr', 'int32Ptr'};fcnNum=fcnNum+1;

% int stasdr_get_rfic_ctrl_out ( struct stasdr * dev , uint8_t * ctrl_out );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_rfic_ctrl_out'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint8Ptr'};fcnNum=fcnNum+1;

% int stasdr_get_pll_lock_state ( struct stasdr * dev , _Bool * locked );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_pll_lock_state'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'boolPtr'};fcnNum=fcnNum+1;

% int stasdr_get_pll_enable ( struct stasdr * dev , _Bool * enabled );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_pll_enable'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'boolPtr'};fcnNum=fcnNum+1;

% int stasdr_set_pll_enable ( struct stasdr * dev , _Bool enable );
fcns.thunkname{fcnNum}='int32voidPtr_BoolThunk';fcns.name{fcnNum}='stasdr_set_pll_enable'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'bool'};fcnNum=fcnNum+1;

% int stasdr_get_pll_refclk_range ( struct stasdr * dev , const struct stasdr_range ** range );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_pll_refclk_range'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_rangePtrPtr'};fcnNum=fcnNum+1;

% int stasdr_get_pll_refclk ( struct stasdr * dev , uint64_t * frequency );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_pll_refclk'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', [ u64_type 'Ptr']};fcnNum=fcnNum+1;

% int stasdr_set_pll_refclk ( struct stasdr * dev , uint64_t frequency );
fcns.thunkname{fcnNum}=['int32voidPtr' u64_type 'Thunk'];fcns.name{fcnNum}='stasdr_set_pll_refclk'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', u64_type };fcnNum=fcnNum+1;

% int stasdr_get_pll_register ( struct stasdr * dev , uint8_t address , uint32_t * val );
fcns.thunkname{fcnNum}='int32voidPtruint8voidPtrThunk';fcns.name{fcnNum}='stasdr_get_pll_register'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint8', 'uint32Ptr'};fcnNum=fcnNum+1;

% int stasdr_set_pll_register ( struct stasdr * dev , uint8_t address , uint32_t val );
fcns.thunkname{fcnNum}='int32voidPtruint8uint32Thunk';fcns.name{fcnNum}='stasdr_set_pll_register'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'uint8', 'uint32'};fcnNum=fcnNum+1;

% int stasdr_get_power_source ( struct stasdr * dev , stasdr_power_sources * val );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_power_source'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_power_sourcesPtr'};fcnNum=fcnNum+1;

% int stasdr_get_clock_select ( struct stasdr * dev , stasdr_clock_select * sel );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_clock_select'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_clock_selectPtr'};fcnNum=fcnNum+1;

% int stasdr_set_clock_select ( struct stasdr * dev , stasdr_clock_select sel );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_clock_selectThunk';fcns.name{fcnNum}='stasdr_set_clock_select'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_clock_select'};fcnNum=fcnNum+1;

% int stasdr_get_clock_output ( struct stasdr * dev , _Bool * state );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_clock_output'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'boolPtr'};fcnNum=fcnNum+1;

% int stasdr_set_clock_output ( struct stasdr * dev , _Bool enable );
fcns.thunkname{fcnNum}='int32voidPtr_BoolThunk';fcns.name{fcnNum}='stasdr_set_clock_output'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'bool'};fcnNum=fcnNum+1;

% int stasdr_get_pmic_register ( struct stasdr * dev , stasdr_pmic_register reg , void * val );
fcns.thunkname{fcnNum}='int32voidPtrstasdr_pmic_registervoidPtrThunk';fcns.name{fcnNum}='stasdr_get_pmic_register'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_pmic_register', 'singlePtr'};fcnNum=fcnNum+1;

% int stasdr_get_rf_switch_config ( struct stasdr * dev , stasdr_rf_switch_config * config );
fcns.thunkname{fcnNum}='int32voidPtrvoidPtrThunk';fcns.name{fcnNum}='stasdr_get_rf_switch_config'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='int32'; fcns.RHS{fcnNum}={'stasdrPtr', 'stasdr_rf_switch_configPtr'};fcnNum=fcnNum+1;

% const char* stasdr_image_type_to_string(stasdr_image_type type);
fcns.thunkname{fcnNum}='cstringint32Thunk';fcns.name{fcnNum}='stasdr_image_type_to_string'; fcns.calltype{fcnNum}='Thunk'; fcns.LHS{fcnNum}='cstring'; fcns.RHS{fcnNum}={'stasdr_image_type'};fcnNum=fcnNum+1;

%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% Structures
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

structs.stasdr.members=struct('');

structs.stasdr_devinfo.members=struct('backend',  'stasdr_backend', ...
                                       'serial',   'int8#33', ...
                                       'usb_bus',  'uint8', ...
                                       'usb_addr', 'uint8', ...
                                       'instance', 'uint32', ...
                                       'manufacturer', 'int8#33', ...
                                       'product', 'int8#33');

structs.stasdr_version.members=struct('major',    'uint16', ...
                                       'minor',    'uint16', ...
                                       'patch',    'uint16', ...
                                       'describe', 'cstring');

structs.stasdr_rational_rate.members=struct('integer', u64_type, ...
                                             'num',     u64_type, ...
                                             'den',     u64_type);

structs.stasdr_quick_tune.members=struct('freqsel', 'uint8', ...
                                          'vcocap',  'uint8', ...
                                          'nint',    'uint16', ...
                                          'nfrac',   'uint32', ...
                                          'flags',   'uint8');

structs.stasdr_trigger.members=struct('channel',   'stasdr_channel', ...
                                       'role',      'stasdr_trigger_role', ...
                                       'signal',    'stasdr_trigger_signal', ...
                                       'options',   u64_type);

structs.stasdr_metadata.members=struct('timestamp',     u64_type, ...
                                        'flags',        'uint32', ...
                                        'status',       'uint32', ...
                                        'actual_count', 'uint32', ...
                                        'reserved',     'uint8#32');

% NOTE: cannot stasdr_init_stream, so this struct is unusable
%structs.stasdr_stream.members=struct('');

structs.stasdr_image.members=struct('magic',     'int8#8', ...
                                     'checksum',  'uint8#32', ...
                                     'version',   'stasdr_version', ...
                                     'timestamp',  u64_type, ...
                                     'serial',    'int8#34', ...
                                     'reserved',  'int8#128', ...
                                     'type',      'stasdr_image_type', ...
                                     'address',   'uint32', ...
                                     'length',    'uint32', ...
                                     'data',      'uint8Ptr');

structs.stasdr_lms_dc_cals.members=struct('lpf_tuning', 'int16', ...
                                           'tx_lpf_i',   'int16', ...
                                           'tx_lpf_q',   'int16', ...
                                           'rx_lpf_i',   'int16', ...
                                           'rx_lpf_q',   'int16', ...
                                           'dc_ref',     'int16', ...
                                           'rxvga2a_i',  'int16', ...
                                           'rxvga2a_q',  'int16', ...
                                           'rxvga2b_i',  'int16', ...
                                           'rxvga2b_q',  'int16');

structs.stasdr_range.members=struct('min',    'int64', ...
                                     'max',    'int64', ...
                                     'step',   'int64', ...
                                     'scale',  'single');

structs.stasdr_gain_modes.members=struct('name',   'cstring', ...
                                          'mode',   'stasdr_gain_mode');

structs.stasdr_loopback_modes.members=struct('name',   'cstring', ...
                                              'mode',   'stasdr_loopback');

structs.stasdr_rf_switch_config.members=struct('tx1_rfic_port', 'uint32', ...
                                                'tx1_spdt_port', 'uint32', ...
                                                'tx2_rfic_port', 'uint32', ...
                                                'tx2_spdt_port', 'uint32', ...
                                                'rx1_rfic_port', 'uint32', ...
                                                'rx1_spdt_port', 'uint32', ...
                                                'rx2_rfic_port', 'uint32', ...
                                                'rx2_spdt_port', 'uint32');

% Workaround for MATLAB <= 2015b (64-bit) not identifying the size of the devinfo structure correctly
structs.stasdr_devinfo.packing=4;


%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% Enumerations
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

enuminfo.stasdr_lpf_mode=struct('STASDR_LPF_NORMAL',      0, ...
                                 'STASDR_LPF_BYPASSED',    1, ...
                                 'STASDR_LPF_DISABLED',    2);

enuminfo.stasdr_xb=struct('STASDR_XB_NONE',   0, ...
                           'STASDR_XB_100',    1, ...
                           'STASDR_XB_200',    2, ...
                           'STASDR_XB_300',    3);

enuminfo.stasdr_sampling=struct('STASDR_SAMPLING_UNKNOWN',    0, ...
                                 'STASDR_SAMPLING_INTERNAL',   1, ...
                                 'STASDR_SAMPLING_EXTERNAL',   2);

enuminfo.stasdr_loopback=struct('STASDR_LB_NONE',             0, ...
                                 'STASDR_LB_FIRMWARE',         1, ...
                                 'STASDR_LB_BB_TXLPF_RXVGA2',  2, ...
                                 'STASDR_LB_BB_TXVGA1_RXVGA2', 3, ...
                                 'STASDR_LB_BB_TXLPF_RXLPF',   4, ...
                                 'STASDR_LB_BB_TXVGA1_RXLPF',  5, ...
                                 'STASDR_LB_RF_LNA1',          6, ...
                                 'STASDR_LB_RF_LNA2',          7, ...
                                 'STASDR_LB_RF_LNA3',          8, ...
                                 'STASDR_LB_RFIC_BIST',        9);

enuminfo.stasdr_log_level=struct('STASDR_LOG_LEVEL_VERBOSE',  0, ...
                                  'STASDR_LOG_LEVEL_DEBUG',    1, ...
                                  'STASDR_LOG_LEVEL_INFO',     2, ...
                                  'STASDR_LOG_LEVEL_WARNING',  3, ...
                                  'STASDR_LOG_LEVEL_ERROR',    4, ...
                                  'STASDR_LOG_LEVEL_CRITICAL', 5, ...
                                  'STASDR_LOG_LEVEL_SILENT',   6);

enuminfo.stasdr_gain_mode=struct('STASDR_GAIN_DEFAULT',        0, ...
                                  'STASDR_GAIN_MGC',            1, ...
                                  'STASDR_GAIN_FASTATTACK_AGC', 2, ...
                                  'STASDR_GAIN_SLOWATTACK_AGC', 3, ...
                                  'STASDR_GAIN_HYBRID_AGC',     4);

enuminfo.stasdr_format=struct('STASDR_FORMAT_SC16_Q11',       0, ...
                               'STASDR_FORMAT_SC16_Q11_META',  1);

enuminfo.stasdr_xb200_filter=struct('STASDR_XB200_50M',       0, ...
                                     'STASDR_XB200_144M',      1, ...
                                     'STASDR_XB200_222M',      2, ...
                                     'STASDR_XB200_CUSTOM',    3, ...
                                     'STASDR_XB200_AUTO_1DB',  4, ...
                                     'STASDR_XB200_AUTO_3DB',  5);

enuminfo.stasdr_fpga_size=struct('STASDR_FPGA_UNKNOWN',   0,  ...
                                  'STASDR_FPGA_40KLE',     40, ...
                                  'STASDR_FPGA_115KLE',    115, ...
                                  'STASDR_FPGA_A4',        49, ...
                                  'STASDR_FPGA_A5',        77, ...
                                  'STASDR_FPGA_A9',        301);

enuminfo.stasdr_xb300_trx=struct('STASDR_XB300_TRX_INVAL',   -1, ...
                                  'STASDR_XB300_TRX_TX',       0, ...
                                  'STASDR_XB300_TRX_RX',       1, ...
                                  'STASDR_XB300_TRX_UNSET',    2);

enuminfo.stasdr_xb300_amplifier=struct('STASDR_XB300_AMP_INVAL', -1, ...
                                        'STASDR_XB300_AMP_PA',     0, ...
                                        'STASDR_XB300_AMP_LNA',    1, ...
                                        'STASDR_XB300_AMP_PA_AUX', 2);

enuminfo.stasdr_rx_mux=struct('STASDR_RX_MUX_INVALID',            -1, ...
                               'STASDR_RX_MUX_BASEBAND',            0, ...
                               'STASDR_RX_MUX_BASEBAND_LMS',        0, ...
                               'STASDR_RX_MUX_12BIT_COUNTER',       1, ...
                               'STASDR_RX_MUX_32BIT_COUNTER',       2, ...
                               'STASDR_RX_MUX_DIGITAL_LOOPBACK',    4);
                               % Value 3 is reserved for future use

enuminfo.stasdr_dev_speed=struct('STASDR_DEVICE_SPEED_UNKNOWN',   0, ...
                                  'STASDR_DEVICE_SPEED_HIGH',      1, ...
                                  'STASDR_DEVICE_SPEED_SUPER',     2);

enuminfo.stasdr_smb_mode=struct('STASDR_SMB_MODE_INVALID',   -1, ...
                                 'STASDR_SMB_MODE_DISABLED',   0, ...
                                 'STASDR_SMB_MODE_OUTPUT',     1, ...
                                 'STASDR_SMB_MODE_INPUT',      2, ...
                                 'STASDR_SMB_MODE_UNAVAILBLE', 3);

enuminfo.stasdr_tuning_mode=struct('STASDR_TUNING_MODE_INVALID', -1, ...
                                    'STASDR_TUNING_MODE_HOST',     0, ...
                                    'STASDR_TUNING_MODE_FPGA',     1);

enuminfo.stasdr_cal_module=struct('STASDR_DC_CAL_INVALID',   -1, ...
                                   'STASDR_DC_CAL_LPF_TUNING', 0, ...
                                   'STASDR_DC_CAL_TX_LPF',     1, ...
                                   'STASDR_DC_CAL_RX_LPF',     2, ...
                                   'STASDR_DC_CAL_RXVGA2',     3);

enuminfo.stasdr_image_type=struct('STASDR_IMAGE_TYPE_INVALID',       -1, ...
                                   'STASDR_IMAGE_TYPE_RAW',            0, ...
                                   'STASDR_IMAGE_TYPE_FIRMWARE',       1, ...
                                   'STASDR_IMAGE_TYPE_FPGA_40KLE',     2, ...
                                   'STASDR_IMAGE_TYPE_FPGA_115KLE',    3, ...
                                   'STASDR_IMAGE_TYPE_CALIBRATION',    4, ...
                                   'STASDR_IMAGE_TYPE_RX_DC_CAL',      5, ...
                                   'STASDR_IMAGE_TYPE_TX_DC_CAL',      6, ...
                                   'STASDR_IMAGE_TYPE_RX_IQ_CAL',      7, ...
                                   'STASDR_IMAGE_TYPE_TX_IQ_CAL',      8);

enuminfo.stasdr_backend=struct('STASDR_BACKEND_ANY',      0, ...
                                'STASDR_BACKEND_LINUX',    1, ...
                                'STASDR_BACKEND_LIBUSB',   2, ...
                                'STASDR_BACKEND_CYPRESS',  3, ...
                                'STASDR_BACKEND_DUMMY',    100);

enuminfo.stasdr_module=struct('STASDR_MODULE_RX', 0, ...
                               'STASDR_MODULE_TX', 1);

enuminfo.stasdr_channel=struct('STASDR_MODULE_RX',  0, ...
                                'STASDR_CHANNEL_RX1', 0, ...
                                'STASDR_CHANNEL_RX2', 2, ...
                                'STASDR_MODULE_TX',  1, ...
                                'STASDR_CHANNEL_TX1', 1, ...
                                'STASDR_CHANNEL_TX2', 3);

enuminfo.stasdr_vctcxo_tamer_mode=struct('STASDR_VCTCXO_TAMER_INVALID',  -1, ...
                                          'STASDR_VCTCXO_TAMER_DISABLED',  0, ...
                                          'STASDR_VCTCXO_TAMER_1_PPS',     1, ...
                                          'STASDR_VCTCXO_TAMER_10_MHZ',    2);

enuminfo.stasdr_trigger_role=struct('STASDR_TRIGGER_ROLE_INVALID',   -1, ...
                                     'STASDR_TRIGGER_ROLE_DISABLED',   0, ...
                                     'STASDR_TRIGGER_ROLE_MASTER',     1, ...
                                     'STASDR_TRIGGER_ROLE_SLAVE',      2);

enuminfo.stasdr_correction=struct('STASDR_CORR_LMS_DCOFF_I',  0, ...
                                   'STASDR_CORR_DCOFF_I',      0, ...
                                   'STASDR_CORR_LMS_DCOFF_Q',  1, ...
                                   'STASDR_CORR_DCOFF_Q',      1, ...
                                   'STASDR_CORR_FPGA_PHASE',   2, ...
                                   'STASDR_CORR_PHASE',        2, ...
                                   'STASDR_CORR_FPGA_GAIN',    3, ...
                                   'STASDR_CORR_GAIN',         3);

enuminfo.stasdr_xb200_path=struct('STASDR_XB200_BYPASS',  0, ...
                                   'STASDR_XB200_MIX',     1);

enuminfo.stasdr_trigger_signal=struct('STASDR_TRIGGER_INVALID',  -1,   ...
                                       'STASDR_TRIGGER_J71_4',     0,   ...
                                       'STASDR_TRIGGER_USER_0',    128, ...
                                       'STASDR_TRIGGER_USER_1',    129, ...
                                       'STASDR_TRIGGER_USER_2',    130, ...
                                       'STASDR_TRIGGER_USER_3',    131, ...
                                       'STASDR_TRIGGER_USER_4',    132, ...
                                       'STASDR_TRIGGER_USER_5',    133, ...
                                       'STASDR_TRIGGER_USER_6',    134, ...
                                       'STASDR_TRIGGER_USER_7',    135);

enuminfo.stasdr_lna_gain=struct('STASDR_LNA_GAIN_UNKNOWN',    0, ...
                                 'STASDR_LNA_GAIN_BYPASS',     1, ...
                                 'STASDR_LNA_GAIN_MID',        2, ...
                                 'STASDR_LNA_GAIN_MAX',        3);

enuminfo.stasdr_power_sources=struct('STASDR_UNKNOWN',     0, ...
                                      'STASDR_PS_DC',       1, ...
                                      'STASDR_PS_USB_VBUS', 2);

enuminfo.stasdr_direction=struct('STASDR_RX',        0, ...
                                  'STASDR_MODULE_RX', 0, ...
                                  'STASDR_TX',        1, ...
                                  'STASDR_MODULE_TX', 1);

enuminfo.stasdr_channel_layout=struct('STASDR_RX_X1',  0, ...
                                       'STASDR_TX_X1',  1, ...
                                       'STASDR_RX_X2',  2, ...
                                       'STASDR_TX_X2',  3);

enuminfo.stasdr_pmic_register=struct('STASDR_PMIC_CONFIGURATION',  0, ...
                                      'STASDR_PMIC_VOLTAGE_SHUNT',  1, ...
                                      'STASDR_PMIC_VOLTAGE_BUS',    2, ...
                                      'STASDR_PMIC_POWER',          3, ...
                                      'STASDR_PMIC_CURRENT',        4, ...
                                      'STASDR_PMIC_CALIBRATION',    5);

enuminfo.stasdr_clock_select=struct('CLOCK_SELECT_ONBOARD',    0, ...
                                     'CLOCK_SELECT_EXTERNAL',  1);

enuminfo.stasdr_image_type=struct('STASDR_IMAGE_TYPE_INVALID',  -1, ...
                                  'STASDR_IMAGE_TYPE_RAW',       0, ...
                                  'STASDR_IMAGE_TYPE_FIRMWARE',  1, ...
                                  'STASDR_IMAGE_TYPE_FPGA_40KLE', 2, ...
                                  'STASDR_IMAGE_TYPE_FPGA_115KLE', 3, ...
                                  'STASDR_IMAGE_TYPE_FPGA_A4',    4, ...
                                  'STASDR_IMAGE_TYPE_FPGA_A9',    5, ...
                                  'STASDR_IMAGE_TYPE_CALIBRATION', 6, ...
                                  'STASDR_IMAGE_TYPE_RX_DC_CAL',  7, ...
                                  'STASDR_IMAGE_TYPE_TX_DC_CAL',  8, ...
                                  'STASDR_IMAGE_TYPE_RX_IQ_CAL',  9, ...
                                  'STASDR_IMAGE_TYPE_TX_IQ_CAL',  10, ...
                                  'STASDR_IMAGE_TYPE_FPGA_A5',    11, ...
                                  'STASDR_IMAGE_TYPE_GAIN_CAL',   12);

%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% Output
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

methodinfo=fcns;
