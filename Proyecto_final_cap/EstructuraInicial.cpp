struct t_mechon {
    //num_particulas
    //int m;
    // Longitud en reposo entre dos partículas reales consecutivas
    float longitudSegmentoReal = 0.015f;
    //Lista de particulas
    std::vector<t_particula> particulas;
    //Lista de muelles
    std::vector<t_muelle> muelles;
    //Vector b
    std::vector<Vec3> b;
    //Matriz heptadiagonal (A en el papaer)
    MatrizHeptadiagonal A;



    std::vector<Vec3> getPositions() {
        std::vector<Vec3> sol(particulas.size());

        for (int i = 0; i < particulas.size(); ++i) {
            sol[i] = particulas[i].X;
        }
        return sol;
    }
};
