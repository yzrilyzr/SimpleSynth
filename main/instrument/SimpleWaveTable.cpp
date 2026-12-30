#include "SimpleWaveTable.h"

#include "array/Array.hpp"
#include "array/SampleProvider.h"

using namespace yzrilyzr_array;
using namespace yzrilyzr_simplesynth;
u_sp<SampleProvider> SimpleWaveTable::Piano_Wave = mksp<SampleArrayProvider>(SampleArray(
    {(u_sample)-0.035889767, (u_sample)-0.12808618,  (u_sample)-0.20731224,  (u_sample)-0.26078066,  (u_sample)-0.28022096,  (u_sample)-0.2803125,   (u_sample)-0.28730124, (u_sample)-0.2756737,
     (u_sample)-0.24719992,  (u_sample)-0.2069155,   (u_sample)-0.15286721,  (u_sample)-0.105380416, (u_sample)-0.07757805,  (u_sample)-0.077883236, (u_sample)-0.12576678, (u_sample)-0.19351786,
     (u_sample)-0.25815606,  (u_sample)-0.3208106,   (u_sample)-0.36909086,  (u_sample)-0.42313913,  (u_sample)-0.4801172,   (u_sample)-0.50990325,  (u_sample)-0.52555925, (u_sample)-0.5059969,
     (u_sample)-0.4702292,   (u_sample)-0.4259163,   (u_sample)-0.36658832,  (u_sample)-0.3218177,   (u_sample)-0.2891934,   (u_sample)-0.28797266,  (u_sample)-0.32602924, (u_sample)-0.39451277,
     (u_sample)-0.49409467,  (u_sample)-0.60094,     (u_sample)-0.67448956,  (u_sample)-0.71248513,  (u_sample)-0.71614736,  (u_sample)-0.6816004,   (u_sample)-0.6219367,  (u_sample)-0.5429853,
     (u_sample)-0.45277262,  (u_sample)-0.39347515,  (u_sample)-0.35984373,  (u_sample)-0.347087,    (u_sample)-0.3531602,   (u_sample)-0.35209206,  (u_sample)-0.36280406, (u_sample)-0.38242745,
     (u_sample)-0.41785944,  (u_sample)-0.45399335,  (u_sample)-0.48744163,  (u_sample)-0.51585436,  (u_sample)-0.54231393,  (u_sample)-0.5688345,   (u_sample)-0.57222205, (u_sample)-0.5613269,
     (u_sample)-0.5400556,   (u_sample)-0.51188695,  (u_sample)-0.46943572,  (u_sample)-0.41111484,  (u_sample)-0.35679188,  (u_sample)-0.3101291,   (u_sample)-0.26947844, (u_sample)-0.22418897,
     (u_sample)-0.15833002,  (u_sample)-0.099185154, (u_sample)-0.06524857,  (u_sample)-0.05404828,  (u_sample)-0.055421613, (u_sample)-0.07571642,  (u_sample)-0.10672323, (u_sample)-0.154149,
     (u_sample)-0.20117801,  (u_sample)-0.22342601,  (u_sample)-0.23630482,  (u_sample)-0.23697622,  (u_sample)-0.25043488,  (u_sample)-0.2549211,   (u_sample)-0.22717978, (u_sample)-0.17496261,
     (u_sample)-0.09460738,  (u_sample)-0.012115848, (u_sample)0.0638142,    (u_sample)0.13934751,   (u_sample)0.18634602,   (u_sample)0.19971313,   (u_sample)0.1906186,   (u_sample)0.16412854,
     (u_sample)0.12750633,   (u_sample)0.0769982,    (u_sample)0.017670218,  (u_sample)-0.03747673,  (u_sample)-0.06860561,  (u_sample)-0.08716086,  (u_sample)-0.09079257, (u_sample)-0.09054842,
     (u_sample)-0.0844142,   (u_sample)-0.06573687,  (u_sample)-0.018738365, (u_sample)0.046998505,  (u_sample)0.11850337,   (u_sample)0.18930632,   (u_sample)0.24076052,  (u_sample)0.27033296,
     (u_sample)0.27130955,   (u_sample)0.24985504,   (u_sample)0.22128971,   (u_sample)0.19541001,   (u_sample)0.1449324,    (u_sample)0.095156714,  (u_sample)0.050019838, (u_sample)0.03152562,
     (u_sample)0.029114658,  (u_sample)0.040864285,  (u_sample)0.072634056,  (u_sample)0.10647908,   (u_sample)0.13733329,   (u_sample)0.15421003,   (u_sample)0.1666921,   (u_sample)0.18787195,
     (u_sample)0.22806482,   (u_sample)0.28959015,   (u_sample)0.35560167,   (u_sample)0.4189581,    (u_sample)0.47724846,   (u_sample)0.51853997,   (u_sample)0.5542772,   (u_sample)0.5640736,
     (u_sample)0.5623951,    (u_sample)0.544969,     (u_sample)0.5347148,    (u_sample)0.55763423,   (u_sample)0.6132084,    (u_sample)0.69820243,   (u_sample)0.80251473,  (u_sample)0.9004181,
     (u_sample)0.96841335,   (u_sample)1.0,          (u_sample)0.9820246,    (u_sample)0.93597215,   (u_sample)0.876278,     (u_sample)0.8037355,    (u_sample)0.7285989,   (u_sample)0.6643269,
     (u_sample)0.6270638,    (u_sample)0.6255684,    (u_sample)0.6499527,    (u_sample)0.6738792,    (u_sample)0.67561877,   (u_sample)0.65959656,   (u_sample)0.6371654,   (u_sample)0.61058384,
     (u_sample)0.5858638,    (u_sample)0.56498915,   (u_sample)0.5535142,    (u_sample)0.5456709,    (u_sample)0.53544724,   (u_sample)0.5109409,    (u_sample)0.48536637,  (u_sample)0.45484787,
     (u_sample)0.4199347,    (u_sample)0.36643574,   (u_sample)0.29331338,   (u_sample)0.22122867,   (u_sample)0.1386761,    (u_sample)0.054139838}));
