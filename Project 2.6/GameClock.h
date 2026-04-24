#include <iostream>
#include <random>
#include <fstream>
#include <cmath>
#include <string>
#include<iomanip>
using namespace std;
class GameClock
{
public:
    int day, hour, minute;
    float timer;

    GameClock()
    {
        day = 1;
        hour = 8;
        minute = 0;
        timer = 0.0f;
        Load();
    }

    void Update(float dt)
    {
        timer += dt;

        if (timer >= 1.0f)
        {
            timer = 0.0f;
            minute++;

            if (minute >= 60)
            {
                Save();
                minute = 0;
                hour++;
                if (hour >= 24)
                {
                     hour = 0;
                    day++;
                }
            }
        }
    }

    string GetTimeString()
    {
        string h = to_string(hour);
        string m = to_string(minute);

        if (hour < 10)
            h = "0" + h;
        if (minute < 10)
            m = "0" + m;

        return "Day :" + to_string(day) + " | " + h + ":" + m;
    }

    void Save()
    {
        ofstream file("gametime.txt");
        if (file.is_open())
        {
            file << day << " " << hour << " " << minute;
            file.close();
            cout << "Game Saved!" << endl;
        }
    }

    void Load()
    {
        ifstream file("gametime.txt");
        if (file.is_open())
        {
            file >> day >> hour >> minute;
            file.close();
            cout << "Game Loaded!" << endl;
        }
    }
};
