#include <cmath>
using std::abs;
using std::fabs;
using std::pow;
using std::sqrt;

#include <algorithm>
using std::max;
using std::min;

#include <iostream>
using std::cout;
using std::endl;

#include <random>
using std::mt19937;
using std::normal_distribution;
using std::random_device;

#include <utility>
using std::pair;

#include <vector>
using std::vector;

#include <iomanip>
using std::setprecision;

#include <thread>
#include <mutex>

using std::mutex;
using std::thread;

#include "dataset.hxx"
#include "cell.hxx"
#include "som.hxx"

// To track the cell's coordinates
struct DistanceResult {
    double distance;
    CellIndex index; 
};

CellIndex::CellIndex(): x(-1), y(-1) {
}

CellIndex::CellIndex(int32_t _y, int32_t _x): y(_y), x(_x) {
}

bool CellIndex::operator==(const CellIndex& other) const {
    return y == other.y && x == other.x;
}

ostream& operator<<(ostream& stream, const CellIndex& cell_index) {
    stream << "[y: " << cell_index.y << ", x: " << cell_index.x << "]";
    return stream;
}


SelfOrganizingMap::SelfOrganizingMap(vector<string> _labels, uint32_t _sample_size, uint32_t _height, uint32_t _width, int32_t seed) : labels(_labels), sample_size(_sample_size), width(_height), height(_width) {
    random_number_generator = mt19937(seed);

    initialize_cells();
}

SelfOrganizingMap::SelfOrganizingMap(vector<string> _labels, uint32_t _sample_size, uint32_t _height, uint32_t _width) : labels(_labels), sample_size(_sample_size), height(_height), width(_width) {
    random_device rd;
    random_number_generator = mt19937(rd());

    initialize_cells();
}


void SelfOrganizingMap::initialize_cells() {
    // initialize all the cells in the 2D vectors to NULL
    cells = vector< vector<Cell*> >(height, vector<Cell*>(width, NULL));

    normal_distribution<double> distribution(0.0, 1.0);

    // set each cell such that its values are generated randomly from
    // a normal distribution with mean = 0 and standard deviation = 1
    // (re)set all the label counts for each cell to 0.
    for (uint32_t y = 0; y < height; y++) {
        for (uint32_t x = 0; x < width; x++) {
            cells[y][x] = new Cell(sample_size, random_number_generator, distribution);
            cells[y][x]->reset_label_counts(labels);
            cout << "cell[" << y << "][" << x << "]: " << cells[y][x] << endl;
        }
    }
}

SelfOrganizingMap::~SelfOrganizingMap() {
    /**********
     * TODO: Implement the destructor
     **********/
    for (size_t y = 0; y < height; y++) {
        for (size_t x = 0; x < width; x++) {
            if (cells[y][x] != nullptr) {
                delete cells[y][x];
            }
        }
        cells[y].clear();
    }
    cells.clear();

    /********** ENDTODO **********/
}


double SelfOrganizingMap::distance_function(const Cell *cell, const Sample *sample) {
    double distance = 0;

    /**********
     * TODO: Implement the Euclidian distance function between the cell and
     * sample values.
     **********/
    
    double sum = 0;
    for(size_t i = 0; i<cell->size();i++){
        double diff = ( cell->values[i] - sample->values[i] );
        diff *= diff;
        sum += diff;
    }
    distance = sqrt(sum);

    /********** ENDTODO **********/
    return distance;
}


void calculate_and_store_distance(SelfOrganizingMap *som, const Sample* sample, 
                                  size_t y, size_t x, 
                                  vector<vector<double>> &distances) {
    
    Cell* current_cell = som->cells[y][x];
    double distance = som->distance_function(current_cell, sample);
    
    
    distances[y][x] = distance;
}



CellIndex SelfOrganizingMap::get_best_matching_unit(const Sample *sample) {
    //TODO: Homework 2 - Perform this loop concurrently where
    //a thread will be created for each cell in the SOM so each
    //distance can be calcualted simultaneously.

    CellIndex best_cell_index;

    /**********
     * TODO: Homework 1 - implement getting the best matching unit sequentially
     * (using for loops instead of threads).
     **********/
    // cout<<cells.size();
    // size_t num_rows = cells.size();

    // size_t num_cols = cells[0].size();

    // double minDistance=distance_function(cells[0][0], sample);
    // best_cell_index.x=0;
    // best_cell_index.y=0;
    
    //  for (size_t row = 0; row < num_rows; ++row) {
    
    //     for (size_t col = 0; col < num_cols; ++col) {
    //         Cell* current_cell = cells[row][col];
    //         double current_distance(distance_function(current_cell, sample));
    //         if ( current_distance < minDistance){
    //             minDistance = current_distance;
    //             best_cell_index.x=col;
    //             best_cell_index.y=row;
    //         }
    //     }
    //  }
    ///------------------------------------------------------------------------
  
    vector<thread> threads;
    size_t num_rows = cells.size();

    size_t num_cols = cells[0].size();
    vector<vector<double>> distances(num_rows, vector<double>(num_cols));
    
    for(size_t row = 0; row < num_rows; ++row) {
        for (size_t col = 0; col < num_cols; ++col) {
            
            threads.emplace_back(calculate_and_store_distance, 
                                 this, sample, row, col, ref(distances));
        }
    }

    for(thread& t:threads){
        t.join();
    }
    
    // Searching Minimum distance

    double minDistance = std::numeric_limits<double>::max();
    
    for(size_t row = 0; row < num_rows; ++row) {
        for (size_t col = 0; col < num_cols; ++col) {
            double current_distance = distances[row][col];
            
            if (current_distance < minDistance) {
                minDistance = current_distance;
                best_cell_index.y = row;
                best_cell_index.x = col;
            }
        }
    }
   
    // for(size_t i = 0; i )
    // cout <<"SAMPLE" <<distance_function(cells[0][0], sample )<<"\n";

    /********** ENDTODO **********/
    return best_cell_index;
}


double SelfOrganizingMap::neighborhood_function(const CellIndex &index1, const CellIndex &index2) {
    double theta = 0.0;
    /**********
     * TODO: Homework 1 - implement the SOM neighborhood function (theta).
     **********/

    double manhattan_distance = abs(index1.x - index2.x) + abs(index1.y - index2.y);

    theta = 1.0 / (pow(2.0, manhattan_distance));

    /********** ENDTODO **********/
    return theta;
}

void SelfOrganizingMap::get_neighbors(const CellIndex &bmu_index, int32_t neighbor_radius, vector<CellIndex> &neighbor_indexes) {
    /**********
     * TODO: Homework 1 - implement getting all the neighbor indexes of the BMU
     **********/
    neighbor_indexes.clear();

    
    if (neighbor_radius < 0) {
        
        for (size_t y = 0; y < height; y++) {
            for (size_t x = 0; x < width; x++) {
                neighbor_indexes.push_back(CellIndex(y, x));
            }
        }
    } else {
        
        int32_t y_min = max(0, bmu_index.y - neighbor_radius);
        int32_t y_max = min(static_cast<int32_t>(height - 1), bmu_index.y + neighbor_radius);
        int32_t x_min = max(0, bmu_index.x - neighbor_radius);
        int32_t x_max = min(static_cast<int32_t>(width - 1), bmu_index.x + neighbor_radius);
        
        
        for (int32_t y = y_min; y <= y_max; y++) {
            for (int32_t x = x_min; x <= x_max; x++) {
                
                neighbor_indexes.push_back(CellIndex(y, x));
            }
        }
    }
    

    /********** ENDTODO **********/
}


void SelfOrganizingMap::update_cell(const Sample *sample, const CellIndex &bmu_index, const CellIndex &cell_index, double learning_rate) {
    /**********
     * TODO: Homework 1 - implement the SOM cell update process
     **********/

    // 1. Check if the current cell is the BMU and update its label count.
    if (bmu_index == cell_index) {

        Cell* bmu_cell = cells[bmu_index.y][bmu_index.x];
        bmu_cell->bmu_match(sample->label);
    }
    
    // 2. Get the theta value (neighborhood influence) for this cell.
    double theta = neighborhood_function(bmu_index, cell_index);
    
    // 3. Get the Cell object to update.
    Cell* cell_to_update = cells[cell_index.y][cell_index.x];
    
    // 4. Loop through each dimension (value) of the cell and apply the update rule.
    for (size_t i = 0; i < sample_size; i++) {
        double current_cell_value = cell_to_update->values[i];
        double sample_value = sample->values[i];
        
        // 5. Setting up update rule.
        cell_to_update->values[i] += theta * learning_rate * (sample_value - current_cell_value);
    }

    /********** ENDTODO **********/
}




void train_batch_thread(SelfOrganizingMap* som, const Sample* sample, 
                        double current_learning_rate, int32_t neighbor_radius) {
    
    CellIndex bmu_index = som->get_best_matching_unit(sample);

    vector<CellIndex> neighbor_indexes;
    som->get_neighbors(bmu_index, neighbor_radius, neighbor_indexes);

    vector<Cell*> cells_to_lock;
    for (const CellIndex& index : neighbor_indexes) {
        cells_to_lock.push_back(som->cells[index.y][index.x]);
    }
    
    vector<std::unique_lock<mutex>> locks;

    // Acquire locks for all neighboring cells
    for (Cell* cell : cells_to_lock) {
        locks.emplace_back(cell->cellMutex); 
    }

    for (const CellIndex& neighbor_index : neighbor_indexes) {
        som->update_cell(sample, bmu_index, neighbor_index, current_learning_rate);
    } 

}


void SelfOrganizingMap::train(Dataset *dataset, uint32_t epochs, int32_t neighbor_radius, double learning_rate, double learning_rate_schedule, uint32_t batch_size) {

    
        //TODO: Homework 2 BONUS: Update this loop to be able to
        //update multiple samples simultaneously, locking cells
        //so that their contents can't be accessed or modified 
        //simultaneously by the get_best_matching_unit, get_neighbors
        //and update_cells methods.
        //---------------------------------------------------------
        // for (const Sample* sample : dataset->samples) {
        //     bmu_index = get_best_matching_unit(sample);
        //     // cout << "BMU index: " << bmu_index << endl;

        //     get_neighbors(bmu_index, neighbor_radius, neighbor_indexes);
        //     /*
        //     for (CellIndex index : neighbor_indexes) {
        //         cout << "\tneighbor index: " << index << endl;
        //     }
        //     */

        //     for (CellIndex neighbor_index : neighbor_indexes) {
        //         update_cell(sample, bmu_index, neighbor_index, learning_rate);
        //     }
        // }
        // ---------------------------------------------------------------------

    const uint32_t num_concurrent_threads = batch_size;
    
    // Get all samples
    const vector<const Sample*> all_samples(
        dataset->get_samples().begin(), 
        dataset->get_samples().end()     
    ); 
    
    for (uint32_t epoch = 0; epoch < epochs; epoch++) {
        
        dataset->shuffle();

        for (int32_t y = 0; y < height; y++) {
            for (int32_t x = 0; x < width; x++) {
                cells[y][x]->reset_label_counts(labels);
            }
        }

        vector<thread> threads;
        
        for (const Sample* sample : all_samples) {
            // if the threads is exceeded than number of batch_size then it stops and waits for the oldest thread to complete
            if (threads.size() >= num_concurrent_threads) {
                threads[0].join();
                threads.erase(threads.begin());
            }
            
            // Launch thread for the current sample
            threads.emplace_back(train_batch_thread, this, sample, learning_rate, neighbor_radius);
        }

        // Wait for the final batch of threads to finish
        for (thread& t : threads) {
                t.join();
        }
        
        

        learning_rate = learning_rate * learning_rate_schedule;

        cout << endl << endl;
        cout << "SOM after epoch " << epoch << ", learning rate: " << learning_rate << endl;

        for (int32_t y = 0; y < height; y++) {
            for (int32_t x = 0; x < width; x++) {
                cout << "    ";
                cells[y][x]->print_label_counts(cout);
            }
            cout << endl;
        }
    }
}

void SelfOrganizingMap::print_cell_code() {
        for (int32_t y = 0; y < height; y++) {
            for (int32_t x = 0; x < width; x++) {
                cout << "som->cells[" << y << "][" << x << "]->values = {";

                bool first = true;

                for (int32_t i = 0; i < cells[y][x]->values.size(); i++) {
                    if (first) {
                        first = false;
                    } else {
                        cout << ", ";
                    }
                    cout << setprecision(15) << cells[y][x]->values[i];
                }
                cout << "};" << endl;

                cells[y][x]->reset_label_counts(labels);
            }
        }
}
