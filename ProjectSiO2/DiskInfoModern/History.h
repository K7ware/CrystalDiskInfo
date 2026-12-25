#pragma once

#include <ctime>
#include <deque>
#include <map>
#include <string>
#include <vector>

namespace SiO2::DiskInfo
{
    struct GraphSample
    {
        std::time_t Time;
        int Value;
    };

    struct GraphMetric
    {
        std::wstring Key;
        std::wstring Name;
    };

    struct GraphSeries
    {
        std::vector<GraphSample> Samples;
        int Threshold = -1;
    };

    class DiskHistory
    {
    public:

        void Record(
            const std::wstring& Key,
            int Value,
            std::time_t Time,
            int Threshold = -1);

        bool Contains(const std::wstring& Key) const;

        GraphSeries Read(
            const std::wstring& Disk,
            const std::wstring& Key,
            std::size_t MaxPoints) const;

    private:

        struct Counter
        {
            std::deque<GraphSample> Samples;
            int Threshold = -1;
        };

        std::map<std::wstring, Counter> m_Counters;
    };
}
