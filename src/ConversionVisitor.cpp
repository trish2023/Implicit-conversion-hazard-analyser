#include "ConversionVisitor.h"

#include "clang/AST/Decl.h"
#include "clang/Basic/SourceLocation.h"
#include "clang/Basic/SourceManager.h"

using namespace clang;

ConversionVisitor::ConversionVisitor(ASTContext *Context) : Context(Context) {}

ConversionCategory ConversionVisitor::categorize(QualType Src,
                                                 QualType Dst) const {
    QualType SrcC = Src.getCanonicalType().getUnqualifiedType();
    QualType DstC = Dst.getCanonicalType().getUnqualifiedType();

    if (SrcC.isNull() || DstC.isNull())
        return ConversionCategory::None;

    if (SrcC == DstC)
        return ConversionCategory::None;

    // Enum -> integer is checked first because an enum type also satisfies
    // isIntegerType() in some Clang versions; we want EnumToInt to win.
    if (SrcC->isEnumeralType() && DstC->isIntegerType() &&
        !DstC->isEnumeralType()) {
        return ConversionCategory::EnumToInt;
    }

    // Float -> int truncates the fractional component. This is always a
    // measurable information loss regardless of widths.
    if (SrcC->isFloatingType() && DstC->isIntegerType()) {
        return ConversionCategory::FloatToInt;
    }

    if (SrcC->isIntegerType() && DstC->isIntegerType()) {
        const uint64_t srcSize = Context->getTypeSize(SrcC);
        const uint64_t dstSize = Context->getTypeSize(DstC);
        const bool srcSigned = SrcC->isSignedIntegerType();
        const bool dstSigned = DstC->isSignedIntegerType();

        // A strictly narrower destination loses high bits and dominates a
        // simultaneous sign flip in terms of risk, so check it first.
        if (dstSize < srcSize) {
            return ConversionCategory::Narrowing;
        }
        if (srcSigned != dstSigned) {
            return ConversionCategory::SignChange;
        }
    }

    if (SrcC->isFloatingType() && DstC->isFloatingType()) {
        const uint64_t srcSize = Context->getTypeSize(SrcC);
        const uint64_t dstSize = Context->getTypeSize(DstC);
        if (dstSize < srcSize) {
            return ConversionCategory::Narrowing;
        }
    }

    return ConversionCategory::None;
}

bool ConversionVisitor::VisitImplicitCastExpr(ImplicitCastExpr *E) {
    if (!E || !E->getSubExpr())
        return true;

    QualType srcType = E->getSubExpr()->getType();
    QualType dstType = E->getType();

    // Skip casts that do not change the user-visible type (LValueToRValue,
    // NoOp, qualification-only casts, etc.). The PRD's four categories all
    // require an actual type change, and including these would drown the
    // summary count.
    if (srcType.getCanonicalType().getUnqualifiedType() ==
        dstType.getCanonicalType().getUnqualifiedType()) {
        return true;
    }

    const ConversionCategory cat = categorize(srcType, dstType);
    if (cat == ConversionCategory::None) {
        // Pointer decays, integral promotions like char -> int, and similar
        // type-changing but harmless conversions fall here; we drop them so
        // they don't show up in the summary count.
        return true;
    }

    SourceManager &SM = Context->getSourceManager();
    SourceLocation loc = E->getExprLoc();
    if (loc.isInvalid())
        return true;

    // Conversions inside system headers (e.g. inside libc++ templates) are
    // not actionable for the user editing their own code.
    if (SM.isInSystemHeader(loc))
        return true;

    PresumedLoc PLoc = SM.getPresumedLoc(loc);
    if (PLoc.isInvalid())
        return true;

    ConversionRecord record;
    record.SourceType = srcType.getAsString();
    record.DestType = dstType.getAsString();
    record.Kind = E->getCastKind();
    record.FileName = PLoc.getFilename() ? PLoc.getFilename() : "<unknown>";
    record.Line = PLoc.getLine();
    record.Column = PLoc.getColumn();
    record.Context = ConversionContext::Unknown;
    record.Score = 0;
    record.Node = E;
    record.Category = cat;

    Records.push_back(std::move(record));
    return true;
}
