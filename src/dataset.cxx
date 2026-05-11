#include <algorithm>
using std::find;
using std::shuffle;

#include <cmath>
using std::sqrt;

#include <iostream>
using std::cout;
using std::endl;

#include <fstream>
using std::ifstream;

#include <random>
using std::mt19937;
using std::random_device;

#include <string>
using std::getline;

#include "dataset.hxx"
#include "sample.hxx"

void Dataset::read_samples_from_file(const string &filename) {
    ifstream input_stream(filename);

    string line;
    while (getline(input_stream, line)) {
        Sample *sample = new Sample(line);
        samples.push_back(sample);
        // cout << sample << endl;

        if (find(labels.begin(), labels.end(), sample->label) == labels.end()) {
            labels.push_back(sample->label);
        }
    }

    cout << "dataset labels:";
    for (string label : labels) {
        cout << " " << label;
    }
    cout << endl;
}

Dataset::Dataset(const string &filename, int32_t seed) {
    random_number_generator = mt19937(seed);

    read_samples_from_file(filename);
}

Dataset::Dataset(const string &filename) {
    random_device rd;
    random_number_generator = mt19937(rd());

    read_samples_from_file(filename);
}


Dataset::~Dataset() {
    /**********
     * TODO: Implement the destructor
     **********/
    for (Sample* s : samples) {
        delete s;
    }
    
    
    samples.clear();

    /********** ENDTODO **********/
}

const std::vector<Sample*>& Dataset::get_samples() const {
    return samples;
}

int32_t Dataset::sample_size() {
    if (samples.size() == 0) {
        return -1;
    } else {
        //all samples should be the same size
        return samples[0]->size();
    }
}

void Dataset::get_statistics(vector<double> &sample_means, vector<double> &sample_stds) {
    /**********
     * TODO: Resize the input sample means and calculate
     * the mean for each sample value.
     ***********/

    // size_t num_dimensions = samples.empty() ? 0 : samples[0]->size();
    size_t num_dimensions = samples[0]->size();

    // Resize the output vectors to match the number of dimensions
    sample_means.resize(num_dimensions, 0.0);
    sample_stds.resize(num_dimensions, 0.0);


    // Calculating Sample mean
    for(size_t col = 0; col < num_dimensions; ++col) {
        double sum = 0.0;
        
        for (Sample * sample_ptr : samples) {
            sum += sample_ptr->values[col];
        }
        
        sample_means[col] = sum / samples.size();
    }

    //Calculating Sample stds
    for(size_t col = 0;col < num_dimensions; ++col){
        double sum = 0.0;
        for(Sample * sample_ptr : samples){
            double diff = sample_ptr->values[col] - sample_means[col];
            sum+= diff * diff;
        }
        double variance = sum / samples.size();
        sample_stds[col] = sqrt(variance);
    }
    // cout<< sample_stds[0];

    

    /********** ENDTODO **********/
}

void Dataset::normalize(const vector<double> &sample_means, vector<double> &sample_stds) {
    /**********
     * TODO: Normalize the samples using z-score normalization
     * with the provided means and standard deviations.
     ***********/
    // for (double sample:sample_means){

    //     cout<<"Sample mean: "<< sample;
    // }

    size_t num_dimensions = samples[0]->size();

    // cout<< "Col"<<samples[0]->size();
    // cout<<"Row"<<samples[0]->values[0];
    size_t numOfRows = samples.size();
    for(size_t col = 0; col<num_dimensions;col++){
        for (size_t row = 0; row<numOfRows; row++ ){
            samples[row]->values[col] = ((samples[row]->values[col]) - sample_means[col])/sample_stds[col];
        }
    }



    //cout << "normalized samples: " << endl;

    /********** ENDTODO **********/
}

void Dataset::shuffle() {
    // need to specify the namespace to avoid the compiler being confused
    // with the class's shuffle method.
    std::shuffle(samples.begin(), samples.end(), random_number_generator);
}


Sample* Dataset::operator[](uint32_t index) {
    return samples.at(index);
}
