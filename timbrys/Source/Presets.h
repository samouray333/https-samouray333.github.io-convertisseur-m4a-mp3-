#pragma once
#include <vector>
#include "Params.h"
struct FactoryPreset { const char* group; const char* name; std::vector<std::pair<P::Id, float>> v; };
inline const std::vector<FactoryPreset>& factoryPresets()
{
    using namespace P;
    static const std::vector<FactoryPreset> list {
        { "Départ", "Page blanche", {} },
        { "Départ", "Voix propre", { {hpf,85},{mud,-2.5f},{pres,2},{air,2.5f},{dees,30},{comp,38},{drive,8},{rev,16},{rev_typ,0},{rev_dec,1.2f} } },
        { "Rap", "Couplet frontal", { {hpf,95},{body,1.5f},{mud,-3.5f},{pres,3},{air,2},{dees,38},{comp,58},{comp_sty,1},{drive,22},{tone,18},{rev,13},{rev_typ,1},{rev_dec,0.5f} } },
        { "Rap", "Drill sombre", { {hpf,90},{body,2.5f},{mud,-3},{pres,2},{air,-1},{dees,35},{comp,64},{comp_sty,2},{drive,34},{rev,20},{rev_typ,3},{rev_dec,2.2f},{rev_duck,60},{dly,18},{dly_div,4},{dly_lofi,1} } },
        { "Rap", "Boom bap", { {hpf,110},{body,2},{mud,-2},{pres,2.5f},{dees,25},{comp,55},{comp_sty,1},{drive,42},{rev,12},{rev_typ,1},{rev_dec,0.7f},{dly,14},{dly_div,7},{dly_lofi,1} } },
        { "Rap", "Ad-libs larges", { {hpf,180},{mud,-4},{pres,3},{air,4},{dees,40},{comp,62},{tone,30},{dbl,70},{rev,34},{rev_dec,1.8f},{dly,30},{dly_pp,1},{dly_div,4},{phn_on,1},{phn,35} } },
        { "Mélodique", "Trap mélodique", { {tune_on,1},{tune_spd,8},{hpf,100},{mud,-3},{pres,2.5f},{air,4},{dees,42},{comp,58},{tone,28},{drive,12},{dbl,24},{rev,30},{rev_dec,2.4f},{rev_duck,45},{dly,24},{dly_div,4},{dly_pp,1} } },
        { "Mélodique", "Robot assumé", { {tune_on,1},{tune_spd,0},{hpf,110},{mud,-3},{pres,3},{air,4.5f},{dees,45},{comp,66},{tone,35},{chorus,18},{rev,28},{rev_dec,2},{dly,22},{dly_div,6} } },
        { "Mélodique", "Justesse invisible", { {tune_on,1},{tune_spd,70},{tune_amt,75},{hpf,80},{mud,-2},{pres,1.5f},{air,3},{dees,30},{comp,42},{rev,22},{rev_dec,1.8f} } },
        { "Mélodique", "Nuage", { {tune_on,1},{tune_spd,15},{hpf,120},{mud,-3},{air,5},{dees,48},{comp,55},{tone,25},{chorus,30},{dbl,45},{rev,48},{rev_typ,3},{rev_dec,4.5f},{rev_duck,55},{dly,30},{dly_pp,1},{dly_div,6} } },
        { "Chant", "Pop brillante", { {hpf,95},{mud,-3},{pres,2.5f},{air,5},{dees,45},{comp,52},{tone,32},{dbl,18},{rev,26},{rev_dec,1.7f},{rev_pre,35},{dly,16},{dly_div,4} } },
        { "Chant", "Ballade intime", { {hpf,70},{body,1.5f},{mud,-1.5f},{air,3.5f},{dees,30},{comp,44},{drive,10},{rev,32},{rev_typ,2},{rev_dec,2.8f},{rev_pre,45},{rev_duck,25} } },
        { "Chant", "RnB soyeux", { {hpf,80},{body,1},{mud,-2.5f},{pres,1},{air,4.5f},{dees,40},{comp,50},{drive,14},{tone,18},{dbl,28},{rev,30},{rev_dec,2.1f},{rev_pre,30},{dly,20},{dly_div,6},{dly_pp,1} } },
        { "Chant", "Rock poussé", { {hpf,110},{body,1},{mud,-3},{pres,4},{air,2},{dees,30},{comp,70},{comp_sty,2},{drive,55},{rev,20},{rev_typ,1},{rev_dec,0.9f},{dly,12},{dly_sync,0},{dly_ms,110},{dly_fb,10} } },
        { "Chant", "Chœurs en fond", { {hpf,200},{body,-2},{mud,-4},{pres,-2},{air,3},{dees,55},{comp,65},{chorus,35},{dbl,85},{rev,45},{rev_typ,2},{rev_dec,3},{rev_duck,0} } },
        { "Parole", "Podcast", { {gate_on,1},{gate_thr,-52},{hpf,75},{body,2},{mud,-2.5f},{pres,2},{air,1.5f},{dees,35},{comp,56},{drive,6} } },
        { "Parole", "Voix off cinéma", { {hpf,55},{body,4},{mud,-2},{pres,2.5f},{air,2},{dees,30},{comp,60},{drive,16},{rev,8},{rev_typ,1},{rev_dec,0.5f} } },
        { "Parole", "Livestream", { {gate_on,1},{gate_thr,-48},{hpf,100},{mud,-3},{pres,3},{air,2},{dees,40},{comp,68},{comp_sty,1} } },
        { "Effets", "Appel manqué", { {phn_on,1},{phn,100},{comp,60},{comp_sty,2},{dst_on,1},{dst,22},{rev,10},{rev_typ,1},{rev_dec,0.4f} } },
        { "Effets", "Cassette fondue", { {lof_on,1},{lof,62},{flt_on,1},{flt,-32},{comp,50},{drive,38},{chorus,28},{rev,24},{dly,22},{dly_lofi,1} } },
        { "Effets", "Mégaphone", { {phn_on,1},{phn,80},{dst_on,1},{dst,68},{comp,60},{dly,14},{dly_sync,0},{dly_ms,95},{dly_fb,20} } },
        { "Effets", "Orbite", { {pan_on,1},{pan,75},{flg_on,1},{flg,45},{hpf,130},{air,3},{dees,40},{comp,52},{rev,44},{rev_typ,3},{rev_dec,5},{dly,34},{dly_pp,1},{dly_div,6},{dly_fb,52} } },
        { "Effets", "Sous l'eau", { {flt_on,1},{flt,-66},{chorus,55},{flg_on,1},{flg,30},{comp,55},{rev,50},{rev_typ,3},{rev_dec,4} } },
    };
    return list;
}
// Réglages liés au micro et au morceau : un preset ne les touche jamais
inline bool keptByPresets (P::Id i) { return i == P::in || i == P::out || i == P::lim_on || i == P::tune_key || i == P::tune_scl; }
