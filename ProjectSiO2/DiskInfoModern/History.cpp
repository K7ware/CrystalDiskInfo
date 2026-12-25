#include "pch.h"
#include "History.h"
#include "Settings.h"

#include <algorithm>
#include <cstdio>
#include <fstream>

namespace SiO2::DiskInfo
{
    void DiskHistory::Record(
        const std::wstring& Key,
        int Value,
        std::time_t Time,
        int Threshold)
    {
        auto& Counter = this->m_Counters[Key];
        Counter.Threshold = Threshold;
        auto& Samples = Counter.Samples;
        if (!Samples.empty() && Samples.back().Time == Time)
        {
            Samples.back().Value = Value;
        }
        else if (Samples.empty() || Samples.back().Value != Value)
        {
            if (Samples.size() == 1024) Samples.pop_front();
            Samples.push_back({ Time, Value });
        }
    }

    bool DiskHistory::Contains(const std::wstring& Key) const
    {
        return this->m_Counters.contains(Key);
    }

    GraphSeries DiskHistory::Read(
        const std::wstring& Disk,
        const std::wstring& Key,
        std::size_t MaxPoints) const
    {
        GraphSeries Result;
        auto Entry = this->m_Counters.find(Key);
        if (Entry == this->m_Counters.end()) return Result;
        Result.Threshold = Entry->second.Threshold;

        // Bound the read for the normal point limits. Only an explicit All
        // selection reads the entire original CSV. Never append to it.
        std::map<std::time_t, int> Values;
        if (!Disk.empty() && Disk != L"." && Disk != L".." &&
            Disk.find_first_of(L"\\/:") == std::wstring::npos)
        {
            auto File = ApplicationDirectory() / L"Smart" / Disk / (Key + L".csv");
            std::ifstream Input(File, std::ios::binary | std::ios::ate);
            auto Limit = (std::max<std::streamoff>)(128 * 1024, static_cast<std::streamoff>(MaxPoints) * 40);
            std::string Line;
            if (MaxPoints && Input.tellg() > Limit)
            {
                Input.seekg(-Limit, std::ios::end);
                std::getline(Input, Line);
            }
            else Input.seekg(0);
            while (std::getline(Input, Line))
            {
                std::tm Date = {};
                int Value = 0;
                if (sscanf_s(Line.c_str(), "%4d/%2d/%2d %2d:%2d:%2d,%d",
                    &Date.tm_year, &Date.tm_mon, &Date.tm_mday,
                    &Date.tm_hour, &Date.tm_min, &Date.tm_sec, &Value) != 7) continue;
                Date.tm_year -= 1900;
                --Date.tm_mon;
                Date.tm_isdst = -1;
                auto Time = std::mktime(&Date);
                if (Time > 0 && Time <= std::time(nullptr)) Values[Time] = Value;
            }
        }
        for (const auto& Sample : Entry->second.Samples)
        {
            Values[Sample.Time] = Sample.Value;
        }
        if (MaxPoints && Values.size() > MaxPoints)
        {
            Values.erase(Values.begin(), std::prev(Values.end(), static_cast<std::ptrdiff_t>(MaxPoints)));
        }
        Result.Samples.reserve(Values.size());
        for (auto const& [Time, Value] : Values)
        {
            Result.Samples.push_back({ Time, Value });
        }
        return Result;
    }
}
