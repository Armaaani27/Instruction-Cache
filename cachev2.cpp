#include <iostream>
#include <fstream>
#include <iomanip>
#include <cmath>
#include <string>
using namespace std;

struct configVar
{
    int numSets, setSize, lineSize;
};

struct cacheLine
{
    bool valid;
    int tag;
    int lruCounter;
    bool offsets[32];
};

int main()
{
    configVar configVar;

    // read config file & create ifstream object
    ifstream config("trace.config");
    
    // if statement to exit the program early if the config file can't be opened
    if (!config.is_open())
    {
        cerr << "Error: Could not open configuration file.\n";
        return 1;
    }

    // read in numSets, setSize, and lineSize from config file
    string temp;
    getline(config, temp, ':');
    config >> configVar.numSets;
    config.ignore();
    getline(config, temp, ':');
    config >> configVar.setSize;
    config.ignore();
    getline(config, temp, ':');
    config >> configVar.lineSize;

    config.close();

    // calculate index bits and offset bits
    int indexBits = static_cast<int>(log2(configVar.numSets));
    int offsetBits = static_cast<int>(log2(configVar.lineSize));
    int tagBits = 32 - indexBits - offsetBits;

    // initialize cache as a dynamically allocated 2D array
    cacheLine** cache = new cacheLine*[configVar.numSets];
    for (int i = 0; i < configVar.numSets; ++i)
    {
        cache[i] = new cacheLine[configVar.setSize];
        for (int j = 0; j < configVar.setSize; ++j)
        {
            cache[i][j].valid = false;
            cache[i][j].lruCounter = 0;
            for (int k = 0; k < 32; k++) {
                cache[i][j].offsets[k] = false;
            }
        }
    }

    // create ifstream object
    ifstream dat("trace.dat");

    // check if file can be opened
    if (!dat.is_open())
    {
        cerr << "Error: Could not open trace file.\n";
        return 1;
    }

    cout << "Cache Configuration\n";
    cout << "   " << configVar.numSets << " " << configVar.setSize << "-way set associative entries of line size " << configVar.lineSize << " bytes\n";

    // print headings for cache table
    cout << "Results for Each Reference\n";
    cout << "Ref  Address    Tag   Index Offset    Result\n";
    cout << "---- -------- ------- ----- ------ ------------\n";

    unsigned int tag;
    unsigned int offset;
    unsigned int index;
    unsigned int address;
    int count = 1;
    int temporalCount = 0, spatialCount = 0, missCount = 0, hitCount = 0;
    bool hit, spatial, temporal;
    int lruMax, lruIndex;

    while ((dat >> hex >> address))
    {
        // check alignment
        if (address % 4 != 0) {
            cerr << "Warning: Address " << hex << address << " is not properly aligned. Ignored.\n";
            continue;
        }
        
        // print reference number
        cout << setw(4) << dec << count;

        //calculate tag, index, and offset
        tag = address >> (indexBits + offsetBits);
        index = (address >> offsetBits) & ((1 << indexBits) - 1);
        offset = address & ((1 << offsetBits) - 1);

        // print address, tag, index, and offset
        cout << setw(9) << hex << address << setw(8) << tag << setw(6) << dec << index << setw(7) << offset;

        hit = false;
        spatial = false;
        temporal = false;
        lruMax = -1;
        lruIndex = 0;
        int offsetIndex = offset / 4;

        // iterate through the cache array
        for (int i = 0; i < configVar.setSize; i++)
        {
            // if the tag matches, it's a hit
            if (cache[index][i].valid && cache[index][i].tag == tag)
            {
                hit = true;
        
                if (cache[index][i].offsets[offsetIndex] == true)
                {
                    temporal = true;
                }
                // otherwise, it's a spatial hit
                else
                {
                    spatial = true;
                    cache[index][i].offsets[offsetIndex] = true;
                }
                cache[index][i].lruCounter = 0;
                break;
            }
            if (cache[index][i].lruCounter > lruMax)
            {
                lruMax = cache[index][i].lruCounter;
                lruIndex = i;
            }
        }

        // update cache and print final result
        if (hit == false)
        {
            // if there is a miss, set the valid bit, tag, and reset LRU counter
            missCount++;
            // check for a free spot
            bool freeSpot = false;
            for (int i = 0; i < configVar.setSize; i++) {
                if (cache[index][i].valid == 0) {
                    freeSpot = true;
                    cache[index][i].valid = true;
                    cache[index][i].tag = tag;
                    cache[index][i].offsets[offsetIndex] = true;
                    break;
                }
            }
            // if there is no free spot, set tag, set valid and offset to true
            if (!freeSpot) {
                cache[index][lruIndex].valid = true;
                cache[index][lruIndex].tag = tag;
                cache[index][lruIndex].offsets[offsetIndex] = true;
            }
            
            // update LRU counters
            for (int i = 0; i < configVar.setSize; i++)
            {
                if (cache[index][i].valid)
                {
                    cache[index][i].lruCounter++;
                }
                
            }
            // if there is no free spot, reset LRU counter
            if (!freeSpot) {
                cache[index][lruIndex].lruCounter = 0;

                // reset offsets at lru index
                for (int j = 0; j < 32; j++)
                {
                    cache[index][lruIndex].offsets[j] = false;
                }
                // set position (offset / 4) to true;
                cache[index][lruIndex].offsets[offsetIndex] = true;
            }

            cout << setw(13) << "miss";
        }
        // print spacial hit
        else if (spatial == true)
        {
            hitCount++;
            spatialCount++;
            cout << setw(13) << "spatial hit";
        }
        // print temporal hit
        else
        {
            hitCount++;
            temporalCount++;
            cout << setw(13) << "temporal hit";
        }

        cout << endl;

        count++;  
    }
    
    // close trace file
    dat.close();

    // Print summary
    cout << "\nSimulation Summary Statistics\n";
    cout << "-----------------------------\n";
    cout << "Total hits          : " << hitCount << "\n";
    cout << "Total temporal hits : " << temporalCount << "\n";
    cout << "Total spatial hits  : " << spatialCount << "\n";
    cout << "Total misses        : " << missCount << "\n";
    cout << "Total accesses      : " << dec << count - 1 << "\n";
    cout << "Hit ratio           : " << fixed << setprecision(6) << ((hitCount * 1.0) / ((count - 1) * 1.0)) << "\n";
    cout << "Miss ratio          : " << fixed << setprecision(6) << ((missCount * 1.0) / ((count - 1) * 1.0)) << "\n";
    
    // dynamic memory deallocation
    for (int i = 0; i < configVar.numSets; i++)
    {
        delete[] cache[i];
    }
    delete[] cache;

    return 0;
}
