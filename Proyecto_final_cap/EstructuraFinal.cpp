struct t_melena {
    int numMechones;
    int numBlocks;
    int strandStride;
    int particulasPorMechon;
    int maxRealesPorMechon;
    int totalParticulas;
    int numReales;
    int numVirt;

    int* numParticulasMechon;
    int* blockMaxM;
    float* longitudSegmentoReal;

    float* posX;
    float* posY;
    float* posZ;
    float* velX;
    float* velY;
    float* velZ;
    float* nu;
    float* nuReal;
    float* lambda;
    int* strandId;
    int* prevReal;
    int* sigReal;

    float* springL1;
    float* springK1;
    float* springL2;
    float* springK2;
    float* springL3;
    float* springK3;

    int* realGidAoSoA;
    int* realGids;
    int* virtGids;

    float* bX;
    float* bY;
    float* bZ;
    float* A;
};




melena->posX = new float[totalParticulas]();
melena->posY = new float[totalParticulas]();
melena->posZ = new float[totalParticulas]();
melena->velX = new float[totalParticulas]();
melena->velY = new float[totalParticulas]();
melena->velZ = new float[totalParticulas]();
melena->nu = new float[totalParticulas]();
melena->nuReal = new float[totalParticulas]();
melena->lambda = new float[totalParticulas]();
melena->strandId = new int[totalParticulas]();
melena->prevReal = new int[totalParticulas]();
melena->sigReal = new int[totalParticulas]();
