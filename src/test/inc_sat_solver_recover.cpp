/*++
Copyright (c) 2026 Microsoft Corporation

Module Name:

    inc_sat_solver_recover.cpp

Abstract:

    The incremental SAT solver answers again after a check or a push that
    stopped at its resource limit: the pending formulas are preprocessed.

--*/

#include "ast/reg_decl_plugins.h"
#include "ast/bv_decl_plugin.h"
#include "sat/sat_solver/inc_sat_solver.h"
#include "solver/solver.h"
#include "util/rlimit.h"
#include "util/util.h"

// Returns false if the limit did not stop the check or the push.
static bool tst_recover(unsigned limit, bool use_push) {
    ast_manager m;
    reg_decl_plugins(m);
    bv_util bv(m);
    params_ref p;
    ref<solver> s = mk_inc_sat_solver(m, p);
    expr_ref x(m.mk_const("x", bv.mk_sort(8)), m);
    expr_ref five(bv.mk_numeral(5, 8), m);
    s->assert_expr(m.mk_not(bv.mk_ule(five, x)));
    bool stopped = false;
    {
        scoped_rlimit _limit(m.limit(), limit);
        try {
            if (use_push)
                s->push();
            else
                s->check_sat(0, nullptr);
        }
        catch (z3_exception&) {
        }
        stopped = !m.inc();
    }
    ENSURE(s->check_sat(0, nullptr) == l_true);
    // The formula was internalized inside the scope and is pending again after the pop.
    s->pop(s->get_scope_level());
    ENSURE(s->check_sat(0, nullptr) == l_true);
    return stopped;
}

void tst_inc_sat_solver_recover() {
    for (bool use_push : { false, true }) {
        unsigned limit = 1;
        while (tst_recover(limit, use_push))
            ++limit;
        ENSURE(limit > 1);
    }
}
