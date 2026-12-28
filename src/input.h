#pragma once
// Ignore the LiveArea launch press, including a delayed first controller sample.
struct MenuInput {
    unsigned previous=0;
    unsigned neutralFrames=0;
    unsigned sample(bool valid,unsigned buttons){
        if(!valid)return 0;
        if(neutralFrames<3){
            neutralFrames=buttons?0:neutralFrames+1;
            return 0;
        }
        unsigned edges=buttons&~previous;
        previous=buttons;
        return edges;
    }
};
