/*
 * This file is part of the STA SDK.
 *
 * Copyright (C) 2015-2018 Josh Blum
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */
/* Modified by Searching Thin Air Ltd. on 2026-12-04 for the STA SDK. See NOTICE. */
#include <SoapySDR/Registry.hpp>
#include "stasdr_SoapySDR.hpp"
#include <cstdio>
#include <sstream>
#include <cstdlib>
#include <cstring>

static SoapySDR::Kwargs devinfo_to_kwargs(const stasdr_devinfo &info)
{
    SoapySDR::Kwargs args;

    args["backend"] = stasdr_backend_str(info.backend);
    args["serial"] = std::string(info.serial);

    char buff[100];
    int r = std::sprintf(buff, "0x%02X:0x%02X", int(info.usb_bus), int(info.usb_addr));
    if (r > 0) args["device"] = std::string(buff, r);

    r = std::sprintf(buff, "%u", info.instance);
    if (r > 0) args["instance"] = std::string(buff, r);

    std::string shortSerial(std::string(info.serial));
    //serial can take the value "ANY" on permissions errors
    if (shortSerial.size() > 20) shortSerial.replace(8, 16, "..");
    args["label"] = "STASDR #" + args["instance"] + " [" + shortSerial + "]";

    return args;
}

static stasdr_devinfo kwargs_to_devinfo(const SoapySDR::Kwargs &args)
{
    std::stringstream ss;

    if (args.count("backend") != 0)
    {
        ss << args.at("backend") << ":";
    }
    else ss << "*:";

    if (args.count("device") != 0)
    {
        ss << "device=" << args.at("device") << " ";
    }

    if (args.count("instance") != 0)
    {
        ss << "instance=" << args.at("instance") << " ";
    }

    if (args.count("serial") != 0)
    {
        ss << "serial=" << args.at("serial") << " ";
    }

    stasdr_devinfo info;
    stasdr_init_devinfo(&info);
    stasdr_get_devinfo_from_str(ss.str().c_str(), &info);
    return info;
}

static std::vector<SoapySDR::Kwargs> find_stasdr(const SoapySDR::Kwargs &matchArgs)
{
    const stasdr_devinfo matchinfo = kwargs_to_devinfo(matchArgs);

    std::vector<SoapySDR::Kwargs> results;
    stasdr_devinfo *infos = NULL;
    int ret = 0;
    ret = stasdr_get_device_list(&infos);

    for (int i = 0; i < ret; i++)
    {
        if (stasdr_devinfo_matches(infos+i, &matchinfo))
        {
            results.push_back(devinfo_to_kwargs(infos[i]));
        }
    }

    stasdr_free_device_list(infos);
    return results;
}

static SoapySDR::Device *make_stasdr(const SoapySDR::Kwargs &args)
{
    SoapySDR::Device *stasdr = new stasdr_SoapySDR(kwargs_to_devinfo(args));

    //apply applicable settings found in args
    for (const auto &info : stasdr->getSettingInfo())
    {
        if (args.count(info.key) == 0) continue;
        stasdr->writeSetting(info.key, args.at(info.key));
    }

    return stasdr;
}

static SoapySDR::Registry register__stasdr("stasdr", &find_stasdr, &make_stasdr, SOAPY_SDR_ABI_VERSION);
